/*
 * RemoteControlRX.h
 *
 * Dual-connector update:
 *   - connectorId (1 or 2) stored per instance.
 *   - rxQueue per instance — each RemoteControlRX reads from its own
 *     FreeRTOS queue (rxQueue for C1, rxQueue_c2 for C2).
 *   - main() filters incoming messages by msg_in.connector so that packets
 *     addressed to the other connector are silently discarded.
 *
 * Two instances are created in MainTask:
 *   static RemoteControlRX rc_rx_c1(control_pilot_c1, rc_tx_c1, link,
 *                                   g_state_mutex,    1, link.rxQueue);
 *   static RemoteControlRX rc_rx_c2(control_pilot_c2, rc_tx_c2, link,
 *                                   g_state_mutex_c1, 2, link.rxQueue_c2);
 */

#ifndef SRC_EVDRIVERS_REMOTECONTROLRX_H_
#define SRC_EVDRIVERS_REMOTECONTROLRX_H_

#include "MgmtLink.h"
#include "Task.h"
// #include "OsMutexLockGuard.h"
#include "ControlPilot.h"
#include "RemoteControlTX.h"

extern "C" void RemoteControlTimerCallback(void *obj);

class RemoteControlRX : public Task {
public:
    /**
     * @param _control_pilot  ControlPilot instance for THIS connector.
     * @param _tx             RemoteControlTX instance for THIS connector.
     * @param _link           Shared MgmtLink (single UART).
     * @param mutex           Per-connector state mutex.
     * @param _connectorId    1 = Connector 1, 2 = Connector 2.
     * @param _rxQueue        Per-connector FreeRTOS queue
     *                        (link.rxQueue for C1, link.rxQueue_c2 for C2).
     */
    // RemoteControlRX(ControlPilot     &_control_pilot,
    //                 RemoteControlTX  &_tx,
    //                 MgmtLink         &_link,
    //                 SemaphoreHandle_t mutex,
    //                 uint8_t           _connectorId,
    //                 QueueHandle_t     _rxQueue);
    RemoteControlRX(ControlPilot     &_control_pilot,
                    RemoteControlTX  &_tx,
                    MgmtLink         &_link,
                    uint8_t           _connectorId,
                    QueueHandle_t     _rxQueue);

    virtual ~RemoteControlRX();

    void process_once();
    void init();
    // virtual void main();
    void main() override;
    bool hasPending() const { return uxQueueMessagesWaiting(rxQueue) > 0; }

private:
    SemaphoreHandle_t state_mutex;

    ControlPilot    &control_pilot;
    RemoteControlTX &tx;
    MgmtLink        &link;

    uint8_t       connectorId; /* 1 or 2 — used to filter incoming packets */
    QueueHandle_t rxQueue;     /* This instance reads only from this queue  */

    void startTimer(uint32_t msecs);
    void resetTimer();
    bool timerElapsed();
    uint32_t timer_countdown;
    uint32_t timer_tick;
};

#endif /* SRC_EVDRIVERS_REMOTECONTROLRX_H_ */