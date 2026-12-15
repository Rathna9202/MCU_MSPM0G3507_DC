#ifndef MGMTLINK_H_
#define MGMTLINK_H_

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include "ti/devices/msp/msp.h"
#include "ti/drivers/UART.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

#include "../protobuf/yeti.pb.h"
#include "InterruptBase.h"

#define COBS_BUFFER_SIZE      256
#define RX_QUEUE_SIZE         4
#define TX_MAX_PAYLOAD_SIZE   252
#define RX_MAX_PAYLOAD_SIZE   252
#define COBS_MIN_PAYLOAD_SIZE 2

typedef struct {
    uint8_t rx_packet_buf[TX_MAX_PAYLOAD_SIZE + 8];
    uint8_t idx;
    size_t len;
} MgmtLinkMessage;

class MgmtLink : private InterruptBase {
public:
    static MgmtLink* getInstance();

    // MgmtLink(UART_Regs *uart_regs);
    explicit MgmtLink(UART_Regs *uart_regs);
    MgmtLink();

    /* Read from the default (C1) queue */
    bool read(EverestToMcu *msg, uint32_t timeoutMs);

    /* Read from a specific queue — used by each RemoteControlRX instance */
    bool read(EverestToMcu *msg, uint32_t timeoutMs, QueueHandle_t queue);

    bool write(McuToEverest *msg);

    void uart_debug_send(const char* fmt, ...);
    
    void onRxByteISR(uint8_t byte);
    void onRxErrorISR(void);

    /*
     * Two RX queues — one per connector.
     *   rxQueue    → Connector 1  (RcRxTask_C1 / g_rcRxTaskHandle)
     *   rxQueue_c2 → Connector 2  (RcRxTask_C2 / g_rcRxTaskHandle_C2)
     *
     * The UART ISR broadcasts every received COBS frame to BOTH queues and
     * notifies BOTH tasks. Each RemoteControlRX then filters by connector
     * field inside the decoded protobuf message.
     */
    QueueHandle_t rxQueue;      /* Connector 1 */
    QueueHandle_t rxQueue_c2;   /* Connector 2 */

    bool uartReceiveOnce();
    bool uartReceivePacket(uint32_t timeoutMs);

    void cobsDecodeIsr(uint8_t byte);
    QueueHandle_t mq;

private:
    UART_Regs *uart;
    static MgmtLink* instance;
    static UART_Handle uartHandle;

    uint8_t* decode;
    uint8_t  block;
    uint8_t  code;

    uint8_t cobs_decode_buf[COBS_BUFFER_SIZE];
    uint8_t *cobs_decode_ptr;
    uint8_t cobs_code;
    uint8_t cobs_block;

    uint8_t rx_cobs_buf[COBS_BUFFER_SIZE];
    size_t  rx_cobs_len;
    uint8_t rx_decoded_buf[COBS_BUFFER_SIZE];

    MgmtLinkMessage rx_queue[RX_QUEUE_SIZE];
    uint32_t rx_queue_idx;

    uint8_t rx_queue_head;
    uint8_t rx_queue_tail;
    SemaphoreHandle_t rx_queue_mutex;

    uint8_t tx_packet_buf[COBS_BUFFER_SIZE];
    uint8_t encode_buf[COBS_BUFFER_SIZE];
    volatile bool still_sending;
    SemaphoreHandle_t tx_mutex;

    uint32_t packageDropCount;

    void cobsDecodeResetISR();
    bool handlePacketIsr(uint8_t idx, size_t length);
    bool txSendBuffer(const uint8_t *buf, size_t len);

    /* Shared COBS decode + CRC + protobuf decode helper */
    bool decodePacket(EverestToMcu *msg, uint8_t *data, size_t len);

    MgmtLink(const MgmtLink &) = delete;
    MgmtLink &operator=(const MgmtLink &) = delete;
};

#endif /* MGMTLINK_H_ */