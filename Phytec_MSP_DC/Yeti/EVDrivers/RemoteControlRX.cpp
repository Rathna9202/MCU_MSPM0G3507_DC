/*
 * RemoteControlRX.cpp
 *
 * Dual-connector update:
 *   - Stores connectorId and rxQueue passed from MainTask.
 *   - main() calls link.read(msg, timeout, rxQueue) — reads from the
 *     per-connector queue only.
 *   - After decoding, filters by msg_in.connector:
 *       connector == 0  → broadcast (keep-alive etc.) — process always
 *       connector == connectorId → our packet — process
 *       connector == other       → not for us — discard silently
 *   - All other logic (PWM, coil, lock, reset) is unchanged.
 */

// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>
#include "../EVTasks/MainTask.h"

#include "RemoteControlRX.h"
#include "FirmwareUpdater.h"
#include "../Inc/version_autogen.h"

#include "MgmtLink.h"

#define UART_DBG(fmt, ...) \
    do { MgmtLink* _ml = MgmtLink::getInstance(); \
         if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)
         
extern int reset_cause_int;

/* =========================================================================
 * Constructor
 * =========================================================================*/
// RemoteControlRX::RemoteControlRX(ControlPilot     &_control_pilot,
//                                  RemoteControlTX  &_tx,
//                                  MgmtLink         &_link,
//                                  SemaphoreHandle_t mutex,
//                                  uint8_t           _connectorId,
//                                  QueueHandle_t     _rxQueue)
//     : Task("RControl", STACK_BYTES(2048), 2),
//       control_pilot(_control_pilot),
//       tx(_tx),
//       link(_link),
//       state_mutex(mutex),
//       connectorId(_connectorId),
//       rxQueue(_rxQueue)
// {
// }
RemoteControlRX::RemoteControlRX(ControlPilot     &_control_pilot,
                                 RemoteControlTX  &_tx,
                                 MgmtLink         &_link,
                                 uint8_t           _connectorId,
                                 QueueHandle_t     _rxQueue)
    : Task("RControl", STACK_BYTES(1536), 2),
      control_pilot(_control_pilot),
      tx(_tx),
      link(_link),
      connectorId(_connectorId),
      rxQueue(_rxQueue),
      timer_countdown(0),
      timer_tick(0)
{
}

RemoteControlRX::~RemoteControlRX()
{
}

/* =========================================================================
 * init — send initial handshake messages
 * =========================================================================*/
void RemoteControlRX::init()
{
    DEBUG_PRINT("RemoteControlRX [C%d] Init...\n", connectorId);
    tx.send_keep_alive();
    tx.send_keep_alive();
    tx.send_keep_alive();
    // tx.send_cp_state(to_CpState(InternalCPState::A));
    if (reset_cause_int == 2)
        tx.send_reset_reason(ResetReason::ResetReason_WATCHDOG);
    else
        tx.send_reset_reason(ResetReason::ResetReason_USER);
}

/* =========================================================================
 * main — FreeRTOS task body
 *
 * Reads from the per-connector queue, filters by connector field, then
 * dispatches to the correct ControlPilot / hardware action.
 * =========================================================================*/
void RemoteControlRX::main()
{
    // static int call_count = 0;
    // if (call_count++ < 3) {
    //     printf("[RCRX-C%d] main() called, call_count=%d\n", connectorId, call_count);
    // }
    EverestToMcu msg_in;
    // init();
    startTimer(5000);
    // UART_DBG("RX_main \n");
    /*
     * link.read() with the per-connector queue handle:
     *   C1 instance reads from link.rxQueue
     *   C2 instance reads from link.rxQueue_c2
     *
     * Both queues receive every COBS frame (broadcast from ISR).
     * The connector filter below ensures each instance only acts on its own
     * packets.
     */
    // while(1) {
    // bool ret = link.read(&msg_in, 1000, rxQueue);
    // if (call_count <= 3) {
    //     printf("[RCRX-C%d] calling link.read()\n", connectorId);
    // }
    bool ret = link.read(&msg_in, 0, rxQueue); 
    
    // UART_DBG("RX Before Semaphores\n");
    // xSemaphoreTake(state_mutex, portMAX_DELAY);
    
    // if (!ret) {
    //     xSemaphoreGive(state_mutex);  // ← ADD: always give on failed read
    //     UART_DBG("RX After !Semaphores\n");
    //     return;
    // }
    if(ret){
        // if (call_count <= 10) {
        //     printf("[RCRX-C%d] link.read() returned TRUE, msg connector=%d, payload=%d\n", 
        //            connectorId, msg_in.connector, msg_in.which_payload);
        // }
        /* ── Connector filter ─────────────────────────────────────────────
         * msg_in.connector values:
         *   0 → broadcast (keep-alive, global commands) — always process
         *   1 → Connector 1 only
         *   2 → Connector 2 only
         *
         * If the packet is addressed to the OTHER connector, drop it.
         * ------------------------------------------------------------------*/
        if (msg_in.connector != 0 && msg_in.connector != (int32_t)connectorId) {
            // if (call_count <= 10) {
            //     printf("[RCRX-C%d] Dropping packet for connector %d\n",
            //            connectorId, (int)msg_in.connector);
            // }
            // DEBUG_PRINT("[C%d] Dropping packet for connector %d\n",
            //             connectorId, (int)msg_in.connector);
            // UART_DBG("RX After Connector Semaphores\n");
            // xSemaphoreGive(state_mutex);
            return;
        }

        // DEBUG_PRINT("[C%d] Processing packet which_payload=%d connector=%d\n",
        //             connectorId, (int)msg_in.which_payload, (int)msg_in.connector);

        switch (msg_in.which_payload) {

        /* ── Keep-alive ───────────────────────────────────────────────── */
        case EverestToMcu_keep_alive_tag:
            resetTimer();
            break;

        /* ── Motor lock ───────────────────────────────────────────────── */
        case EverestToMcu_connector_lock_tag:
            // DEBUG_PRINT("[C%d] Received connector_lock %d\n",
            //             connectorId, (int)msg_in.payload.connector_lock);
            control_pilot.connector_lock(msg_in.payload.connector_lock);
            break;

        /* ── PWM duty cycle ───────────────────────────────────────────── */
        case EverestToMcu_pwm_duty_cycle_tag:
            // DEBUG_PRINT("[C%d] Received pwm_duty_cycle %d\n",
            //        connectorId, (int)msg_in.payload.pwm_duty_cycle);
            if (msg_in.payload.pwm_duty_cycle == 0) {
                // printf("[C%d] PWM_F\n", connectorId);
                control_pilot.pwm_F();
            } else if (msg_in.payload.pwm_duty_cycle >= 10000) {
                control_pilot.pwm_off();
                // printf("[C%d] PWM_OFF\n", connectorId);
            } else {
                control_pilot.pwm_on(msg_in.payload.pwm_duty_cycle / 10000.0f);
                // printf("[C%d] PWM_ON\n", connectorId);
            }
            // Wake ControlPilot for immediate state machine evaluation
            control_pilot.notifyCoilCommand();
            break;

        /* ── Coil state (AC or DC relay on/off) ───────────────────────────
         * FIX: coil_type used to be logged and then ignored — every coil
         * command (AC or DC) fell through to allow_power_on(), which only
         * drives the AC coil via the CP state machine. Since PowerSwitch's
         * setCoilGPIO() ALSO used to gang the AC and DC pins together, this
         * meant every AC or DC packet energised BOTH relays for the
         * connector. Now we branch on coil_type:
         *   COIL_AC          → existing AC path (CP-state-machine driven)
         *   COIL_DC1/COIL_DC2 → direct, independent DC coil control
         * 
         * FAST-PATH OPTIMIZATION: Notify ControlPilot task immediately to
         * bypass the 100ms polling delay and achieve <60ms response time.
         * ------------------------------------------------------------- */
        case EverestToMcu_set_coil_state_request_tag: {
            CoilType coilType = msg_in.payload.set_coil_state_request.coil_type;
            bool     coilOn   = msg_in.payload.set_coil_state_request.coil_state;

            // printf("[C%d] Received set_coil_state coil_type=%d coil_state=%d\n",
            //        connectorId, (int)coilType, (int)coilOn);

            switch (coilType) {
            case CoilType_COIL_AC:
                control_pilot.allow_power_on(coilOn);
                // Wake ControlPilot task immediately for fast response
                control_pilot.notifyCoilCommand();
                // xTaskNotifyGive(cpTaskHandle);
                // printf("CoilType_COIL_AC\n");
                break;
            case CoilType_COIL_DC1:
            case CoilType_COIL_DC2:
                control_pilot.set_dc_coil(coilOn);
                // Wake ControlPilot task immediately for fast response
                control_pilot.notifyCoilCommand();
                // printf("CoilType_COIL_DC\n");
                break;
            case CoilType_COIL_PRE:
                control_pilot.set_pre_coil(coilOn);
                // Wake ControlPilot task immediately for fast response
                control_pilot.notifyCoilCommand();
                // printf("CoilType_COIL_Pre\n");
                break;
            default:
                // printf("[C%d] set_coil_state: unknown coil_type=%d, ignored\n",
                //             connectorId, (int)coilType);
                break;
            }
            break;
        }

        /* ── System reset ─────────────────────────────────────────────── */
        case EverestToMcu_reset_tag:
            // printf("[C%d] Received reset\n", connectorId);
            reset_flags = 0;
            NVIC_SystemReset();
            break;

        // default:
        //     DEBUG_PRINT("[C%d] Unknown payload tag %d\n",
        //                 connectorId, (int)msg_in.which_payload);
        //     break;
        }
    }
    else {
        // UART_DBG("RX_RET_Exit \n");
    }
    // UART_DBG("RX After Semaphores\n");
    // xSemaphoreGive(state_mutex);
    // }
}

/* =========================================================================
 * Software timer helpers
 * =========================================================================*/
void RemoteControlRX::startTimer(uint32_t msecs)
{
    timer_countdown = msecs;
    timer_tick      = xTaskGetTickCount();
}

void RemoteControlRX::resetTimer()
{
    timer_tick = xTaskGetTickCount();
}

bool RemoteControlRX::timerElapsed()
{
    if (timer_tick != 0 &&
        xTaskGetTickCount() - timer_tick > timer_countdown)
        return true;
    return false;
}