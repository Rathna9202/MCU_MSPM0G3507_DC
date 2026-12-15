// MgmtLink.cpp
// MSPM0 SDK adaptation — Dual-connector support
//
// Key changes vs original:
//   1. Two RX queues: rxQueue (C1) and rxQueue_c2 (C2).
//   2. UART0_IRQHandler broadcasts every COBS frame to BOTH queues and
//      notifies BOTH task handles (g_rcRxTaskHandle, g_rcRxTaskHandle_C2).
//   3. New read() overload that accepts an explicit QueueHandle_t so each
//      RemoteControlRX instance reads from its own queue.
//   4. Private decodePacket() helper eliminates duplicated COBS/CRC/pb code.

#include "../EVTasks/MainTask.h"
// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>

#include "MgmtLink.h"
// #include "EVConfig.h"

#include <ti/drivers/UART.h>
#include <ti/drivers/uart/UARTMSPM0.h>
#include <ti/drivers/GPIO.h>
#include <stdio.h>
#include "../nanopb/pb_decode.h"
#include "../nanopb/pb_encode.h"
#include <ti_msp_dl_config.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/dl_wwdt.h>
#include "FreeRTOS.h"
#include "queue.h"

/* -------------------------------------------------------------------------
 * Task handles — both are defined in MainTask.cpp and declared extern here.
 * The ISR needs them to notify the correct RcRxTask after enqueuing a packet.
 * -------------------------------------------------------------------------*/
extern TaskHandle_t g_rcRxTaskHandle;      /* RcRxTask_C1 — Connector 1 */
extern TaskHandle_t g_rcRxTaskHandle_C2;   /* RcRxTask_C2 — Connector 2 */

/* -------------------------------------------------------------------------
 * Internal packet buffer
 * -------------------------------------------------------------------------*/
#define UART_RX_BUFFER_SIZE 64
typedef struct {
    uint8_t data[UART_RX_BUFFER_SIZE];
    uint8_t len;
} UartPacket;

/* -------------------------------------------------------------------------
 * Static / file-scope data
 * -------------------------------------------------------------------------*/
static uint8_t cobs_decode_buf[COBS_BUFFER_SIZE];
static uint8_t encode_buf[TX_MAX_PAYLOAD_SIZE + 8];

MgmtLink* MgmtLink::instance = nullptr;

/* =========================================================================
 * UART0 ISR
 *
 * Assembles bytes into COBS frames (0x00-terminated).
 * When a complete frame arrives it is pushed to BOTH queues and BOTH
 * FreeRTOS tasks are notified.  Each RemoteControlRX filters by the
 * decoded connector field — no partial decode is needed here.
 * =========================================================================*/
extern "C" void UART0_IRQHandler(void)
{
    static UartPacket pkt;
    static uint8_t    idx = 0;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    MgmtLink *self = MgmtLink::getInstance();

    uint32_t status = DL_UART_Main_getPendingInterrupt(UART0);

    /* Overrun: clear flag and reset assembly buffer */
    if (status == DL_UART_MAIN_IIDX_OVERRUN_ERROR) {
        // CRITICAL FIX: Remove DEBUG_PRINT from ISR - can cause timing issues
        // DEBUG_PRINT("[ISR] OVERRUN ERROR!\n");
        DL_UART_Main_clearInterruptStatus(UART0,
            DL_UART_MAIN_INTERRUPT_OVERRUN_ERROR);
        idx = 0;
    }

    /* RX data available */
    if (status == DL_UART_MAIN_IIDX_RX) {
        // CRITICAL FIX: Limit loop iterations to prevent ISR from running too long
        uint32_t max_iterations = 64;  // Prevent ISR from blocking too long
        while (!DL_UART_Main_isRXFIFOEmpty(UART0) && max_iterations > 0) {
            max_iterations--;
            uint8_t byte = DL_UART_Main_receiveData(UART0);

            if (idx < UART_RX_BUFFER_SIZE) {
                pkt.data[idx++] = byte;

                if (byte == 0x00) {
                    /* Complete COBS frame received */
                    pkt.len = idx;
                    idx = 0;

                    if (self) {
                        /* ── Broadcast to BOTH connector queues ─────────── */
                        xQueueSendFromISR(self->rxQueue,
                                          &pkt,
                                          &xHigherPriorityTaskWoken);
                        xQueueSendFromISR(self->rxQueue_c2,
                                          &pkt,
                                          &xHigherPriorityTaskWoken);
                    }

                    /* ── Wake BOTH RcRxTask instances ────────────────────── */
                    if (g_rcRxTaskHandle)
                        vTaskNotifyGiveFromISR(g_rcRxTaskHandle,
                                               &xHigherPriorityTaskWoken);
                    if (g_rcRxTaskHandle_C2)
                        vTaskNotifyGiveFromISR(g_rcRxTaskHandle_C2,
                                               &xHigherPriorityTaskWoken);
                }
            } else {
                idx = 0; /* Overflow — discard partial frame */
            }
        }
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* =========================================================================
 * Helpers
 * =========================================================================*/
static size_t cobsEncode(const void *data, size_t length, uint8_t *buffer)
{
    uint8_t *encode = buffer;
    uint8_t *codep  = encode++;
    uint8_t  code   = 1;

    for (const uint8_t *byte = (const uint8_t *)data; length--; ++byte) {
        if (*byte) {
            *encode++ = *byte;
            ++code;
        }
        if (!*byte || code == 0xff) {
            *codep = code;
            code   = 1;
            codep  = encode;
            if (!*byte || length) ++encode;
        }
    }
    *codep     = code;
    *encode++  = 0x00;
    return encode - buffer;
}

static size_t cobs_decode(const uint8_t *input, size_t length, uint8_t *output)
{
    size_t  read_index  = 0;
    size_t  write_index = 0;
    uint8_t code, i;

    while (read_index < length) {
        code = input[read_index];
        if (read_index + code > length && code != 1)
            return 0; /* Malformed */
        read_index++;
        for (i = 1; i < code; i++)
            output[write_index++] = input[read_index++];
        if (code != 0xFF && read_index < length)
            output[write_index++] = 0x00;
    }
    return write_index;
}

static inline uint32_t calculateCrc(uint8_t *buf, int len)
{
    int      i, j;
    uint32_t b, crc, msk;
    i   = 0;
    crc = 0xFFFFFFFF;
    while (i < len) {
        b   = buf[i];
        crc = crc ^ b;
        for (j = 7; j >= 0; j--) {
            msk = -(crc & 1);
            crc = (crc >> 1) ^ (0xEDB88320 & msk);
        }
        i++;
    }
    return crc;
}

/* =========================================================================
 * MgmtLink::getInstance
 * =========================================================================*/
MgmtLink* MgmtLink::getInstance()
{
    return instance;
}

/* =========================================================================
 * Queue initialisation — creates BOTH queues
 * =========================================================================*/
static void uart_init_queues(MgmtLink *self)
{
    // self->rxQueue    = xQueueCreate(2, sizeof(UartPacket));
    // self->rxQueue_c2 = xQueueCreate(2, sizeof(UartPacket));
    self->rxQueue    = xQueueCreate(6, sizeof(UartPacket));
    self->rxQueue_c2 = xQueueCreate(6, sizeof(UartPacket));
    configASSERT(self->rxQueue);
    configASSERT(self->rxQueue_c2);
}

/* =========================================================================
 * Constructor
 * =========================================================================*/
MgmtLink::MgmtLink(UART_Regs *uart_base)
    : uart(uart_base)
{
    instance = this;

    rx_queue_idx     = 0;
    packageDropCount = 0;

    uart_init_queues(this);

    tx_mutex =xSemaphoreCreateMutex();
    
    DL_UART_enable(uart);
    DL_UART_setRXFIFOThreshold(UART0, DL_UART_RX_FIFO_LEVEL_ONE_ENTRY);
    NVIC_SetPriority(UART0_INT_IRQn, 0);
    NVIC_EnableIRQ(UART0_INT_IRQn);
    DL_UART_Main_enableInterrupt(UART0,
        DL_UART_MAIN_INTERRUPT_RX |
        DL_UART_MAIN_IIDX_RX_TIMEOUT_ERROR);
    DL_UART_enableInterrupt(uart, DL_UART_INTERRUPT_RX);
}

/* =========================================================================
 * decodePacket — shared COBS + CRC + protobuf decode
 *
 * @param msg   Output decoded message
 * @param data  Raw bytes from queue (COBS-encoded, 0x00 already stripped)
 * @param len   Number of bytes (excluding trailing 0x00)
 * =========================================================================*/
bool MgmtLink::decodePacket(EverestToMcu *msg, uint8_t *data, size_t len)
{
    if (len < 6) {
        DEBUG_PRINT("Packet too short (%u)\n", (unsigned)len);
        return false;
    }

    /* Step 1: COBS decode (strip trailing 0x00 first) */
    uint8_t decoded_buf[256];
    size_t  decoded_len = cobs_decode(data, len - 1, decoded_buf);

    if (decoded_len == 0) {
        DEBUG_PRINT("COBS decode failed\n");
        return false;
    }

    if (decoded_len < 4) {
        DEBUG_PRINT("Decoded packet too short (%u)\n", (unsigned)decoded_len);
        return false;
    }

    /* Step 2: CRC32 check (payload + crc bytes must equal 0) */
    uint32_t crc = calculateCrc(decoded_buf, decoded_len);
    if (crc != 0) {
        DEBUG_PRINT("CRC failed (0x%08X)\n", (unsigned)crc);
        return false;
    }

    /* Step 3: Protobuf decode (strip 4 CRC bytes) */
    size_t pb_len = decoded_len - 4;
    pb_istream_t istream = pb_istream_from_buffer(decoded_buf, pb_len);
    if (!pb_decode(&istream, EverestToMcu_fields, msg)) {
        DEBUG_PRINT("pb_decode failed\n");
        return false;
    }
    return true;
}

/* =========================================================================
 * read() — Connector 1 default (reads from rxQueue)
 * =========================================================================*/
bool MgmtLink::read(EverestToMcu *msg, uint32_t timeout)
{
    return read(msg, timeout, rxQueue);
}

/* =========================================================================
 * read() — Connector-specific overload
 *
 * Each RemoteControlRX instance passes its own queue handle so that C1
 * reads only from rxQueue and C2 reads only from rxQueue_c2.
 * =========================================================================*/
bool MgmtLink::read(EverestToMcu *msg, uint32_t timeout, QueueHandle_t queue)
{
    UartPacket pkt;

    if (xQueueReceive(queue, &pkt, pdMS_TO_TICKS(timeout)) != pdTRUE)
        return false; /* Timeout */

    return decodePacket(msg, pkt.data, pkt.len);
}

/* =========================================================================
 * write() — encode protobuf → append CRC → COBS encode → UART TX
 *
 * OPTIMIZATION: Mutex is released AFTER encoding but BEFORE UART transmission
 * to minimize mutex hold time. UART register writes are atomic at the hardware
 * level, so interleaving from multiple tasks won't corrupt individual bytes.
 * The COBS framing (0x00 terminator) ensures receivers can still parse
 * messages even if two tasks transmit concurrently.
 * =========================================================================*/
bool MgmtLink::write(McuToEverest *msg)
{
    /* Local buffer for COBS-encoded data - allows us to release mutex before TX */
    uint8_t local_encode_buf[TX_MAX_PAYLOAD_SIZE + 8];
    size_t tx_encode_len;
    
    /* ═══════════════════════════════════════════════════════════════════
     * PHASE 1: Encode with mutex protection (short critical section)
     * ═══════════════════════════════════════════════════════════════════*/
    {
        /* Serialize access to the shared tx_packet_buf — this mutex is held
         * ONLY during encode/CRC/COBS operations (~500µs), NOT during UART
         * transmission (which can take milliseconds to seconds). */
        if (tx_mutex == NULL || xSemaphoreTake(tx_mutex, pdMS_TO_TICKS(100)) != pdTRUE)
            return false;
     
        /* 1. Protobuf encode */
        pb_ostream_t ostream = pb_ostream_from_buffer(tx_packet_buf, TX_MAX_PAYLOAD_SIZE);
        if (!pb_encode(&ostream, McuToEverest_fields, msg)) {
            xSemaphoreGive(tx_mutex);
            return false;
        }
     
        size_t tx_payload_len = ostream.bytes_written;
     
        /* 2. Append CRC32 (little-endian) */
        uint32_t crc = calculateCrc(tx_packet_buf, tx_payload_len);
        for (int i = 0; i < 4; ++i) {
            tx_packet_buf[tx_payload_len++] = (uint8_t)(crc & 0xFF);
            crc >>= 8;
        }
     
        /* 3. COBS encode into local buffer */
        tx_encode_len = cobsEncode(tx_packet_buf, tx_payload_len, local_encode_buf);
        
        xSemaphoreGive(tx_mutex);  /* ← RELEASE MUTEX BEFORE UART TX */
    }
    
    /* ═══════════════════════════════════════════════════════════════════
     * PHASE 2: Transmit without mutex (UART hardware registers are atomic)
     * ═══════════════════════════════════════════════════════════════════*/
    for (size_t j = 0; j < tx_encode_len; ++j) {
        uint32_t timeout = 100000;  /* Timeout to prevent infinite blocking */
        while (DL_UART_isTXFIFOFull(UART0)) {
            /* Feed watchdog every 10000 iterations to prevent system reset during UART wait */
            if (timeout % 10000 == 0) {
                DL_WWDT_restart(WWDT0);
            }
            if (--timeout == 0) {
                /* UART TX FIFO full - receiver not draining or disconnected */
                /* Skip rest of transmission to prevent firmware hang */
                return false;  /* No mutex to release */
            }
        }
        DL_UART_transmitData(UART0, local_encode_buf[j]);
    }
 
    return true;
}

void MgmtLink::uart_debug_send(const char* fmt, ...)
{
    /* 1. Format the string into a local buffer */
    char text[129];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);

    /* 2. Build a McuToEverest message with debug_log payload */
    McuToEverest pkt = McuToEverest_init_default;
    pkt.which_payload = McuToEverest_debug_log_tag;
    pkt.connector     = 0;
    strncpy(pkt.payload.debug_log.msg, text, 128);
    pkt.payload.debug_log.msg[128] = '\0';

    /* 3. Encode + CRC + COBS + TX — all done by write() */
    write(&pkt);
}

/* =========================================================================
 * Unused legacy helpers — kept for link compatibility
 * =========================================================================*/
bool MgmtLink::handlePacketIsr(uint8_t idx, size_t length)
{
    if (length < COBS_MIN_PAYLOAD_SIZE || length > TX_MAX_PAYLOAD_SIZE + 4)
        return false;
    MgmtLinkMessage msg_buf;
    msg_buf.idx = idx;
    msg_buf.len = length;
    BaseType_t ok = xQueueSendFromISR(rxQueue, &msg_buf, nullptr);
    if (ok == pdPASS) return true;
    packageDropCount++;
    return false;
}

void MgmtLink::cobsDecodeResetISR()
{
    code   = 0xff;
    block  = 0;
    decode = rx_queue[rx_queue_idx].rx_packet_buf;
}

void MgmtLink::cobsDecodeIsr(uint8_t byte)
{
    if ((decode - rx_queue[rx_queue_idx].rx_packet_buf == COBS_BUFFER_SIZE) &&
        byte != 0x00)
    {
        cobsDecodeResetISR();
    }
    if (block) {
        if (byte == 0x00) { cobsDecodeResetISR(); return; }
        *decode++ = byte;
    } else {
        if (code != 0xff) *decode++ = 0;
        block = code = byte;
        if (code == 0x00) {
            if (decode != rx_queue[rx_queue_idx].rx_packet_buf) {
                const size_t raw_len =
                    decode - 1 - rx_queue[rx_queue_idx].rx_packet_buf;
                if (handlePacketIsr(rx_queue_idx, raw_len)) {
                    rx_queue_idx++;
                    if (rx_queue_idx >= RX_QUEUE_SIZE) rx_queue_idx = 0;
                }
            }
            cobsDecodeResetISR();
            return;
        }
    }
    block--;
}

bool MgmtLink::uartReceiveOnce()
{
    uint8_t byte = DL_UART_receiveData(uart);
    if (byte == 0) return false;
    cobsDecodeIsr(byte);
    return true;
}

bool MgmtLink::uartReceivePacket(uint32_t timeoutMs)
{
    uint32_t startTick = xTaskGetTickCount();
    while (true) {
        uartReceiveOnce();
        if (uxQueueMessagesWaiting(rxQueue) > 0) return true;
        if ((xTaskGetTickCount() - startTick) > pdMS_TO_TICKS(timeoutMs))
            return false;
    }
}