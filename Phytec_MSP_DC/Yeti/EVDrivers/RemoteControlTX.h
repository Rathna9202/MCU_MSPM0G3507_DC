/*
 * RemoteControlTX.h
 *
 * Dual-connector update:
 *   - Constructor now takes connectorId (1 or 2).
 *   - All send_*() functions tag outgoing McuToEverest messages with
 *     msg_out.connector = connectorId so the host (phyverso_cli / EVerest)
 *     knows which physical connector each event belongs to.
 *   - send_keep_alive() continues to use connector = 0 (broadcast).
 *
 * Two instances are created in MainTask:
 *   static RemoteControlTX rc_tx_c1(link, 1);
 *   static RemoteControlTX rc_tx_c2(link, 2);
 */

#ifndef SRC_EVDRIVERS_REMOTECONTROLTX_H_
#define SRC_EVDRIVERS_REMOTECONTROLTX_H_

#include "MgmtLink.h"
#include "timers.h"

class RemoteControlTX {
public:
    /**
     * @param _link        Shared MgmtLink (single UART, both connectors).
     * @param _connectorId 1 for Connector 1, 2 for Connector 2.
     *                     0 is reserved for broadcast (keep-alive).
     */
    RemoteControlTX(MgmtLink &_link, uint8_t _connectorId);
    virtual ~RemoteControlTX();

    void send_reset_reason(ResetReason r);
    void send_cp_state(CpState s, uint8_t connector_id = 0);
    void send_relais_state(bool on, uint8_t connector_id = 0);
    void send_error_flags(ErrorFlags f, uint8_t connector_id = 0);
    void send_telemetry(Telemetry t);
    void send_pp_state(PpState p, uint8_t connector_id = 0);
    void send_lock_state(LockState l, uint8_t connector_id = 0);
    void send_keep_alive();
    void send_temperature(uint16_t raw_adc_value, uint8_t sensor_index = 0);
    uint8_t getConnectorId() const { return connectorId; }

private:
    MgmtLink &link;
    uint8_t   connectorId;  /* 1 or 2 — set on every outgoing message */

    TimerHandle_t txTimer;
    uint32_t     *txTimerArg;
    uint8_t       txCnt;
};

#endif /* SRC_EVDRIVERS_REMOTECONTROLTX_H_ */