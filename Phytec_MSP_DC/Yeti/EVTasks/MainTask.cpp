/*
 * MainTask.cpp — Dual-connector (C1 + C2) with per-connector peripherals
 *
 * Dual-connector update summary:
 *
 *  1. Two RemoteControlTX instances: rc_tx_c1(link, 1) and rc_tx_c2(link, 2).
 *     Each tags its outgoing protobuf messages with the correct connector field.
 *
 *  2. Two RemoteControlRX instances, each carrying:
 *       - connectorId (1 or 2)
 *       - per-connector queue (link.rxQueue for C1, link.rxQueue_c2 for C2)
 *     RemoteControlRX filters received packets by connector field internally.
 *
 *  3. Two separate task handles:
 *       g_rcRxTaskHandle    → RcRxTask_C1
 *       g_rcRxTaskHandle_C2 → RcRxTask_C2
 *     The UART ISR in MgmtLink.cpp notifies both handles on every RX frame.
 *
 *  4. Rcd objects use per-connector GPIO:
 *       rcd1 → RCD_TEST(PA9)   + RCD_DC_ERROR(PB5)
 *       rcd2 → RCD2_TEST(PB9)  + RCD2_DC_ERROR(PB8)
 *
 *  5. PT100 uses rc_tx_c1 (temperature is global, sent on connector 1).
 *
 * SysConfig hardware wiring summary:
 * ─────────────────────────────────────────────────────────────────────────────
 *  CONNECTOR 1                         CONNECTOR 2
 * ─────────────────────────────────────────────────────────────────────────────
 *  CP PWM   TIMG0/CCP0 → PB10          TIMG0/CCP1 → PA13
 *  CP ADC   PA27 (MEM_IDX_0)           PA26 (MEM_IDX_1)
 *  CP_ENABLE PB24 (shared)             PB24 (shared)
 *  Coil     POWERSWITCH_L1 (TIMA1/PB4) POWERSWITCH_L2L3 (TIMG6/PB3)
 *  RCD TEST PA9                         PB9
 *  RCD ERR  PB5                         PB8
 *  Lock PWM TIMA0/PA0                  TIMG8/PA3
 *  Lock DIR PB6                         PB7
 *  Lock nSLP PA12 (shared)             PA12 (shared)
 * ─────────────────────────────────────────────────────────────────────────────
 */

#include <errno.h>
// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>

#include "MainTask.h"
#include <stdio.h>

// #include "../EVDrivers/ADE7978.h"
#include "../EVDrivers/Adc.h"
#include "../EVDrivers/ControlPilot.h"
#include "../EVDrivers/Fan.h"
#include "../EVDrivers/FirmwareUpdater.h"
#include "../EVDrivers/Gpio.h"
#include "../EVDrivers/PowerSwitch.h"
// #include "../EVDrivers/Rcd.h"
#include "../EVDrivers/Sensor.h"
#include "../EVDrivers/RemoteControlRX.h"
#include "../EVDrivers/RemoteControlTX.h"
// #include "../EVDrivers/SpiBus.h"
// #include "../EVDrivers/EVConfig.h"

#include <ti/devices/msp/m0p/mspm0g350x.h>
#include <ti/driverlib/dl_timer.h>
#include <ti/driverlib/dl_adc12.h>
#include <ti/driverlib/dl_uart.h>
// #include <ti/driverlib/dl_spi.h>
#include "ti/devices/msp/peripherals/m0p/hw_sysctl.h"
#include "FreeRTOS.h"

/* ── Per-connector state mutexes ─────────────────────────────────────────── */
// SemaphoreHandle_t g_state_mutex    = nullptr;   /* Connector 1 */
// SemaphoreHandle_t g_state_mutex_c2 = nullptr;   /* Connector 2 */

extern const DL_DAC12_Config gADC12_Config;
// extern const DL_UART_Config  gUART1_Config;
// extern const DL_SPI_Config   gSPI3_Config;

// #if YETI_RELEASE == 1
// extern const DL_SPI_Config gSPI2_Config;
// #endif

volatile extern int reset_flags;
float hard_limit;
int   reset_cause_int;

reset_cause_t reset_cause_get(void);
const char*   reset_cause_get_name(reset_cause_t reset_cause);

/*
 * FreeRTOS task handles for both RcRxTask instances.
 * The UART ISR in MgmtLink.cpp references both externs to notify the
 * correct task when a packet arrives.
 *
 *   g_rcRxTaskHandle    → RcRxTask_C1 (Connector 1)
 *   g_rcRxTaskHandle_C2 → RcRxTask_C2 (Connector 2)
 */
Sensor *g_Sensor = nullptr;

TaskHandle_t g_rcRxTaskHandle    = NULL;   /* Connector 1 */
TaskHandle_t g_rcRxTaskHandle_C2 = NULL;   /* Connector 2 */

/* ─────────────────────────────────────────────────────────────────────────────
 * Dummy power meter (no real ADE7978 on this board)
 * ─────────────────────────────────────────────────────────────────────────────*/
// class DummyADE7978 : public ADE7978 {
// public:
//     DummyADE7978(Gpio &cs, Gpio &irq, PowerSwitch *ps)
//         : ADE7978(cs, irq, ps) {}

//     void softReset() override {
//         static bool p = false;
//         if (!p) { DEBUG_PRINT("[DummyADE] softReset()\n"); p = true; }
//     }
//     void setup() override {
//         static bool p = false;
//         if (!p) { DEBUG_PRINT("[DummyADE] setup()\n"); p = true; }
//     }
//     void set_over_current_limit(float lim) override {
//         static bool p = false;
//         if (!p) { DEBUG_PRINT("[DummyADE] OC limit=%.1fA\n", lim); p = true; }
//     }
//     uint32_t getVRMS(Line l)    override { return 2300000; }
//     uint32_t getTEMP(Line l)    override { return 25; }
//     uint32_t getIRMS(Line l)    override { return 1000; }
//     int32_t  getWATTHR(Line l)  override { return 0; }
//     int32_t  getWATT(Line l)    override { return 230; }
//     uint16_t getPERIOD(Line l)  override { return 50; }
//     uint32_t getSTATUS1()       override { return 0; }
//     int32_t  getTotalWATTHR()   override { return 0; }
//     void     resetWATTHR()      override {}
//     void     HAL_GPIO_EXTI_Callback(uint16_t pin) override {}
//     uint32_t getMaxFreq() const override { return 1000000; }
//     void     chipSelect(bool e)  override {}
//     void     initialize()        override {}
//     void     setChipSelect(bool e) override {}
// };

/* ─────────────────────────────────────────────────────────────────────────────
 * FreeRTOS task entry points
 * ─────────────────────────────────────────────────────────────────────────────*/

/*
 * RcRxTask — one instance per connector.
 *
 * ulTaskNotifyTake() blocks until the UART ISR fires
 * vTaskNotifyGiveFromISR() for this task handle.
 * Then rc_rx->runInCurrent() calls RemoteControlRX::main() which reads
 * from the per-connector queue and filters by connector field.
 */
// extern "C" void RcRxTask(void *argument)
// {
//     // RemoteControlRX *rc_rx = (RemoteControlRX *)argument;
//     RemoteControlRX *rc_rx = static_cast<RemoteControlRX *>(argument);
//     if (rc_rx == nullptr) return;
//     DEBUG_PRINT("[RXTASK] RcRxTask started (connector ID check in RemoteControlRX)\n");
//     for (;;) {
//         ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
//         printf("[RXTASK] Processing RX packet...\n");
//         rc_rx->runInCurrent();
//     }
// }
extern "C" void RcRxTask(void *argument)
{
    RemoteControlRX *rc_rx = static_cast<RemoteControlRX *>(argument);
    if (rc_rx == nullptr) { 
        // printf("[RXTASK] ERROR: NULL argument passed to RcRxTask!\n");
        vTaskDelete(NULL); 
        return; 
    }
    
    // printf("[RXTASK] RcRxTask started successfully\n");

    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* drain EVERYTHING that is queued, not just one packet */
        while (rc_rx->hasPending()) {
            rc_rx->runInCurrent();
        }
    }
}

extern "C" void CpTask(void *argument)
{
    // ControlPilot *cp = (ControlPilot *)argument;
    ControlPilot *cp = static_cast<ControlPilot *>(argument);
    // if (cp == nullptr) {
    //     printf("[CPTASK] ERROR: NULL argument passed to CpTask!\n");
    //     return;
    // }
    // printf("[CPTASK] CpTask started successfully\n");
    // uint32_t loopCount = 0;
    for(;;) {
        // if (loopCount == 0 || loopCount == 1 || loopCount == 2) {
        //     printf("[CPTASK] CpTask loop iteration %u - calling cp->runInCurrent()\n", (unsigned int)loopCount);
        // }
        cp->runInCurrent();
        vTaskDelay(pdMS_TO_TICKS(5));
        
        /* Print status every 1000 loops (5 seconds) to track activity and watchdog health */
        // if (++loopCount % 1000 == 0) {
        //     TickType_t uptime = xTaskGetTickCount();
        //     // printf("[SYSTEM] CpTask loop %u | Uptime: %u s | Heap: %u bytes\n", 
        //     //        (unsigned int)loopCount,
        //     //        (unsigned int)((uptime * 1000UL) / configTICK_RATE_HZ / 1000UL),
        //     //        (unsigned int)xPortGetFreeHeapSize());
        // }
    }
}

/* ─────────────────────────────────────────────────────────────────────────────
 * StartMainTask
 * ─────────────────────────────────────────────────────────────────────────────*/
extern "C" void StartMainTask(void *argument)
{
    // printf("\n========================================\n");
    // printf("[MAINTASK] StartMainTask entered\n");
    // printf("========================================\n");
    
    static int start_counter = 0;
    // DEBUG_PRINT("\n[DEBUG] StartMainTask invoked %d times\n", ++start_counter);

    /* ── Mutexes ──────────────────────────────────────────────────────────── */
    // g_state_mutex = xSemaphoreCreateMutex();
    // if (!g_state_mutex) { DEBUG_PRINT("FATAL: state mutex C1\n"); while (1); }

    // g_state_mutex_c2 = xSemaphoreCreateMutex();
    // if (!g_state_mutex_c2) { DEBUG_PRINT("FATAL: state mutex C2\n"); while (1); }

    // printf("[MAINTASK] Mutexes created\n");
    // DEBUG_PRINT("Mutexes created\n");
    // vTaskDelay(pdMS_TO_TICKS(200));

    /* ── Current-limit jumper ─────────────────────────────────────────────── */
    /* CFG → PA4 */
    // static Gpio current_limit_cfg(GPIO_GRP_0_CFG_PORT, GPIO_GRP_0_CFG_PIN);
    // hard_limit = current_limit_cfg.read() ? 16.0f : 32.0f;
    // DEBUG_PRINT("Hard current limit: %.0f A\n", hard_limit);
    // vTaskDelay(pdMS_TO_TICKS(10));

    /* ─────────────────────────────────────────────────────────────────────────
     * POWER SWITCHES  (GPIO coil control – PWM timers removed)
     *   ps_c1  coilId=1 → Coil_AC1  GPIOB.3  (IOMUX_PINCM16)
     *   ps_c2  coilId=2 → Coil_AC2    GPIOB.4  (IOMUX_PINCM17)
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] Starting PowerSwitches...\n");
    // DEBUG_PRINT("Starting PowerSwitches...\n");

    static Gpio l1mirror   (GPIO_GRP_0_MIRROR_L1_PORT,   GPIO_GRP_0_MIRROR_L1_PIN);
    static Gpio l2l3mirror (GPIO_GRP_0_MIRROR_L2L3_PORT, GPIO_GRP_0_MIRROR_L2L3_PIN);

    static PowerSwitch ps_c1(l1mirror, l2l3mirror, /*coilId=*/ 1);
    static PowerSwitch ps_c2(l1mirror, l2l3mirror, /*coilId=*/ 2);

    // printf("[MAINTASK] PowerSwitches constructed OK\n");
    // DEBUG_PRINT("PowerSwitches constructed OK\n");
    vTaskDelay(pdMS_TO_TICKS(10));

    /* ─────────────────────────────────────────────────────────────────────────
     * FAN CONTROLLER (PWM speed control for 4 fans)
     *   Fans powered via AC/DC relay circuits (PowerSwitch controls power)
     *   Fan 1: TIMG6 CCP0 (PB2)   Fan 2: TIMG6 CCP1 (PB11)
     *   Fan 3: TIMG7 CCP0 (PA28)  Fan 4: TIMG7 CCP1 (PA4)
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] Starting Fan Controller...\n");
    // DEBUG_PRINT("Starting Fan Controller...\n");
    Fan::init();
    // printf("[MAINTASK] Fan Controller initialized (PWM timers running at 0%%)\n");
    // DEBUG_PRINT("Fan Controller initialized (PWM timers running at 0%%)\n");
    
    // Print status for debugging
    Fan::printStatus();

    // /* ── Power meter (shared, dummy) ─────────────────────────────────────── */
    // printf("[MAINTASK] Starting Powermeter...\n");
    // DEBUG_PRINT("Starting Powermeter...\n");

    // static Gpio meter_cs(GPIO_GRP_0_METER_CS_PORT, GPIO_GRP_0_METER_CS_PIN);
    // static Gpio pm_irq1 (GPIO_GRP_0_PM_IRQ1_PORT,  GPIO_GRP_0_PM_IRQ1_PIN);
    // static DummyADE7978 power_meter(meter_cs, pm_irq1, &ps_c1);

    // static SpiBus spi_bus(SPI2_INST, 1000000);
    // spi_bus.initialize({ &power_meter });
    // power_meter.softReset();
    // power_meter.setup();
    // power_meter.set_over_current_limit(hard_limit * 1.5f);

    /* ─────────────────────────────────────────────────────────────────────────
     * RCDs — BYPASSED: RCD objects created but functionality disabled
     *
     *   rcd1  connectorId=1  RCD_TEST→PA9   RCD_DC_ERROR→PB5  powerSwitch=&ps_c1
     *   rcd2  connectorId=2  RCD2_TEST→PB9  RCD2_DC_ERROR→PB8 powerSwitch=&ps_c2
     *
     *   Objects are created for ControlPilot compatibility, but RCD interrupts
     *   and error checking are disabled in Rcd.cpp constructor.
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] RCDs BYPASSED - Creating dummy objects for compatibility...\n");
    // DEBUG_PRINT("RCDs BYPASSED - Creating dummy objects for compatibility...\n");

    /* Connector 1 RCD GPIOs */
    // static Gpio rcd_testout (GPIO_GRP_0_RCD_TEST_PORT,     GPIO_GRP_0_RCD_TEST_PIN);
    // static Gpio rcd_errorin (GPIO_GRP_0_RCD_DC_ERROR_PORT, GPIO_GRP_0_RCD_DC_ERROR_PIN);
    // static Gpio rcd_pwmin   (GPIO_RCD_PWM_IN_C0_PORT,      GPIO_RCD_PWM_IN_C0_PIN);

    // static Rcd rcd1(rcd_testout, rcd_errorin, rcd_pwmin,
    //                 RCD_PWM_IN_INST, &ps_c1, /*connectorId=*/ 1);

    // /* Connector 2 RCD GPIOs — separate pins from SysConfig */
    // static Gpio rcd2_testout(GPIO_GRP_0_RCD2_TEST_PORT,     GPIO_GRP_0_RCD2_TEST_PIN);
    // static Gpio rcd2_errorin(GPIO_GRP_0_RCD2_DC_ERROR_PORT, GPIO_GRP_0_RCD2_DC_ERROR_PIN);

    // static Rcd rcd2(rcd2_testout, rcd2_errorin, rcd_pwmin,
    //                 RCD_PWM_IN_INST, &ps_c2, /*connectorId=*/ 2);

    /* ── ADC — shared by both connectors ─────────────────────────────────── */
    // printf("[MAINTASK] Starting ADC...\n");
    // DEBUG_PRINT("Starting ADC...\n");
    static Adc adc;

    /* ─────────────────────────────────────────────────────────────────────────
     * CONTROL PILOT HALs
     *   control_pilot_hal_c1 → TIMG0/CCP0 → PB10, ADC PA27
     *   control_pilot_hal_c2 → TIMG0/CCP1 → PA13, ADC PA26
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] Starting ControlPilot HAL C1 (TIMG0/CCP0 PB10, ADC PA27)...\n");
    // DEBUG_PRINT("Starting ControlPilot HAL C1 (TIMG0/CCP0 PB10, ADC PA27)...\n");
    static Gpio cp_enable_c1(GPIO_GRP_0_CP_ENABLE_PORT, GPIO_GRP_0_CP_ENABLE_PIN);
    static ControlPilot_HAL control_pilot_hal_c1(
        CP3V3_INST, adc, &cp_enable_c1, CpConnector::CONNECTOR_1);

    // printf("[MAINTASK] Starting ControlPilot HAL C2 (TIMG0/CCP1 PA13, ADC PA26)...\n");
    // DEBUG_PRINT("Starting ControlPilot HAL C2 (TIMG0/CCP1 PA13, ADC PA26)...\n");
    static Gpio cp_enable_c2(GPIO_GRP_0_CP_ENABLE_PORT, GPIO_GRP_0_CP_ENABLE_PIN);
    static ControlPilot_HAL control_pilot_hal_c2(
        CP3V3_INST, adc, &cp_enable_c2, CpConnector::CONNECTOR_2);

    /* ── UART / Management link (single UART0, shared by both connectors) ── */
    // printf("[MAINTASK] Starting MgmtLink...\n");
    // DEBUG_PRINT("Starting MgmtLink...\n");
    static MgmtLink link(UART0);

    /* ─────────────────────────────────────────────────────────────────────────
     * RemoteControlTX — one instance per connector
     *
     *   rc_tx_c1(link, 1) → tags all TX messages with connector=1
     *   rc_tx_c2(link, 2) → tags all TX messages with connector=2
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] Start RemoteControl TX C1...\n");
    // DEBUG_PRINT("Start RemoteControl TX C1...\n");
    static RemoteControlTX rc_tx_c1(link, 1);

    // printf("[MAINTASK] Start RemoteControl TX C2...\n");
    // DEBUG_PRINT("Start RemoteControl TX C2...\n");
    static RemoteControlTX rc_tx_c2(link, 2);

    /* Sensor temperature sensor (ADC12_1/DMA_CH1/PB18, no separate task) */
    // printf("[MAINTASK] Start Sensor...\n");
    // DEBUG_PRINT("Start Sensor...\n");
    static Sensor sensor(rc_tx_c1, rc_tx_c2);
    g_Sensor = &sensor;

    /* ─────────────────────────────────────────────────────────────────────────
     * CONTROL PILOT state machines
     *   control_pilot_c1 → hal_c1, rc_tx_c1, ps_c1, rcd1
     *   control_pilot_c2 → hal_c2, rc_tx_c2, ps_c2, rcd2
     * ─────────────────────────────────────────────────────────────────────────*/
    // DEBUG_PRINT("Starting ControlPilot C1...\n");
    // static ControlPilot control_pilot_c1(
    //     control_pilot_hal_c1, rc_tx_c1, ps_c1, power_meter,
    //     /*connector_id=*/ 1);   // BUG FIX: was omitted → both instances defaulted to 1

    // DEBUG_PRINT("Starting ControlPilot C2...\n");
    // static ControlPilot control_pilot_c2(
    //     control_pilot_hal_c2, rc_tx_c2, ps_c2, power_meter,
    //     /*connector_id=*/ 2);   // BUG FIX: was omitted → both instances defaulted to 1

    // printf("[MAINTASK] Starting ControlPilot C1...\n");
    // DEBUG_PRINT("Starting ControlPilot C1...\n");
    static ControlPilot control_pilot_c1(
        control_pilot_hal_c1, rc_tx_c1, ps_c1, 
        /*connector_id=*/ 1);   // BUG FIX: was omitted → both instances defaulted to 1

    // printf("[MAINTASK] Starting ControlPilot C2...\n");
    // DEBUG_PRINT("Starting ControlPilot C2...\n");
    static ControlPilot control_pilot_c2(
        control_pilot_hal_c2, rc_tx_c2, ps_c2, 
        /*connector_id=*/ 2);   // BUG FIX: was omitted → both instances defaulted to 1
    /* ─────────────────────────────────────────────────────────────────────────
     * RemoteControlRX — one per connector
     *
     *   rc_rx_c1: connectorId=1, reads from link.rxQueue
     *   rc_rx_c2: connectorId=2, reads from link.rxQueue_c2
     *
     * The UART ISR broadcasts to both queues; each RX instance filters
     * by the connector field inside the decoded protobuf message.
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] RemoteControlRX C1...\n");
    // DEBUG_PRINT("RemoteControlRX C1...\n");
    static RemoteControlRX rc_rx_c1(control_pilot_c1, rc_tx_c1, link,
                                    1, link.rxQueue);

    // printf("[MAINTASK] RemoteControlRX C2...\n");
    // DEBUG_PRINT("RemoteControlRX C2...\n");
    static RemoteControlRX rc_rx_c2(control_pilot_c2, rc_tx_c2, link,
                                    2, link.rxQueue_c2);

    /* ─────────────────────────────────────────────────────────────────────────
     * FreeRTOS tasks — two complete sets, one per connector
     *
     * Task handles are written into g_rcRxTaskHandle / g_rcRxTaskHandle_C2
     * so the UART ISR (MgmtLink.cpp) can notify the correct task.
     * ─────────────────────────────────────────────────────────────────────────*/
    // printf("[MAINTASK] Creating FreeRTOS tasks...\n");
    xTaskCreate(CpTask,   "CpTask_C2",   768, &control_pilot_c2, 2, NULL);
    // printf("[MAINTASK] Task 1/4: CpTask_C2 created\n");
    xTaskCreate(CpTask,   "CpTask_C1",   768, &control_pilot_c1, 2, NULL);
    // printf("[MAINTASK] Task 2/4: CpTask_C1 created\n");
    xTaskCreate(RcRxTask, "RcRxTask_C1", 768, &rc_rx_c1,         3, &g_rcRxTaskHandle);
    // printf("[MAINTASK] Task 3/4: RcRxTask_C1 created\n");
    xTaskCreate(RcRxTask, "RcRxTask_C2", 768, &rc_rx_c2,         3, &g_rcRxTaskHandle_C2);
    // printf("[MAINTASK] Task 4/4: RcRxTask_C2 created\n");

    
    // printf("[MAINTASK] All tasks created successfully\n");
    // DEBUG_PRINT("All tasks created successfully\n");
    vTaskDelete(NULL);
    while (1) DEBUG_PRINT("Never Reach\n");
}

/* ─────────────────────────────────────────────────────────────────────────────
 * Reset cause utilities (unchanged)
 * ─────────────────────────────────────────────────────────────────────────────*/
#define SYSCTL_RESET_CAUSE_REG  (*(volatile uint32_t *)0x40000010)

reset_cause_t reset_cause_get(void)
{
    return (reset_cause_t)SYSCTL_RESET_CAUSE_REG;
}

const char* reset_cause_get_name(reset_cause_t reset_cause)
{
    const char *name = "TBD";
    switch (reset_cause) {
    case RESET_CAUSE_UNKNOWN:                    name = "UNKNOWN"; break;
    case RESET_CAUSE_LOW_POWER_RESET:            name = "LOW_POWER_RESET"; break;
    case RESET_CAUSE_WINDOW_WATCHDOG_RESET:      name = "WINDOW_WATCHDOG_RESET"; break;
    case RESET_CAUSE_INDEPENDENT_WATCHDOG_RESET: name = "INDEPENDENT_WATCHDOG_RESET"; break;
    case RESET_CAUSE_SOFTWARE_RESET:             name = "SOFTWARE_RESET"; break;
    case RESET_CAUSE_POWER_ON_POWER_DOWN_RESET:  name = "POWER-ON_RESET (POR)"; break;
    case RESET_CAUSE_EXTERNAL_RESET_PIN_RESET:   name = "EXTERNAL_RESET_PIN_RESET"; break;
    case RESET_CAUSE_BROWNOUT_RESET:             name = "BROWNOUT_RESET (BOR)"; break;
    case RESET_CAUSE_OPTION_BYTE_LOADER_RESET:   name = "OPTION BYTE LOADER (OBLRST)"; break;
    }
    return name;
}