/*
 * RemoteControlTX.cpp
 *
 * Dual-connector update:
 *   - Constructor stores connectorId.
 *   - Every send_*() sets msg_out.connector = connectorId so the host can
 *     associate responses with the correct physical connector.
 *   - send_keep_alive() uses connector = 0 (global / not connector-specific).
 */

#include "../EVTasks/MainTask.h"
// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>

#include "RemoteControlTX.h"
// #include "FirmwareUpdater.h"
#include "../Inc/version_autogen.h"
#include "../nanopb/pb_encode.h"
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include <math.h>

extern int reset_cause_int;

/* =========================================================================
 * Constructor / Destructor
 * =========================================================================*/
RemoteControlTX::RemoteControlTX(MgmtLink &_link, uint8_t _connectorId)
    : link(_link),
      connectorId(_connectorId),
      txTimer(nullptr),
      txTimerArg(nullptr),
      txCnt(0)
{
}

RemoteControlTX::~RemoteControlTX()
{
    if (txTimer != nullptr) {
        xTimerStop(txTimer, 0);
        xTimerDelete(txTimer, 0);
        txTimer = nullptr;
    }
}

/* =========================================================================
 * send_reset_reason
 * =========================================================================*/
void RemoteControlTX::send_reset_reason(ResetReason r)
{
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload = McuToEverest_reset_tag;
    msg_out.payload.reset = r;
    msg_out.connector     = connectorId;
    link.write(&msg_out);
}

/* =========================================================================
 * send_cp_state
 * =========================================================================*/
void RemoteControlTX::send_cp_state(CpState cp_state, uint8_t connector_id)
{
    // static int call_count = 0;
    // if (call_count++ < 3) {
    //     printf("[RCTX-C%d] send_cp_state: cp_state=%d\n", connectorId, cp_state);
    // }
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload    = McuToEverest_cp_state_tag;
    msg_out.payload.cp_state = cp_state;
    msg_out.connector        = connectorId;
    link.write(&msg_out);
    // if (call_count <= 3) {
    //     printf("[RCTX-C%d] send_cp_state: message sent\n", connectorId);
    // }
}

/* =========================================================================
 * send_relais_state
 * =========================================================================*/
void RemoteControlTX::send_relais_state(bool on, uint8_t connector_id)
{
    // static int call_count = 0;
    // if (call_count++ < 3) {
    //     printf("[RCTX-C%d] send_relais_state: on=%d\n", connectorId, on);
    // }
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload = McuToEverest_set_coil_state_response_tag;
    msg_out.connector     = connectorId;
    msg_out.payload.set_coil_state_response.coil_type  = CoilType_COIL_AC;
    msg_out.payload.set_coil_state_response.coil_state = on;
    link.write(&msg_out);
}

/* =========================================================================
 * send_error_flags
 * =========================================================================*/
void RemoteControlTX::send_error_flags(ErrorFlags e, uint8_t connector_id)
{
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload    = McuToEverest_error_flags_tag;
    msg_out.connector        = connectorId;
    msg_out.payload.error_flags = e;
    // printf("Error Flag Transmitted\n");
    link.write(&msg_out);
}

/* =========================================================================
 * send_telemetry
 * =========================================================================*/
void RemoteControlTX::send_telemetry(Telemetry t)
{
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload   = McuToEverest_telemetry_tag;
    msg_out.connector       = connectorId;
    msg_out.payload.telemetry = t;
    link.write(&msg_out);
}

/* =========================================================================
 * send_pp_state
 * =========================================================================*/
void RemoteControlTX::send_pp_state(PpState pp_state, uint8_t connector_id)
{
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload    = McuToEverest_pp_state_tag;
    msg_out.payload.pp_state = pp_state;
    msg_out.connector        = connectorId;
    link.write(&msg_out);
}

/* =========================================================================
 * send_lock_state
 * =========================================================================*/
void RemoteControlTX::send_lock_state(LockState lock_state, uint8_t connector_id)
{
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload       = McuToEverest_lock_state_tag;
    msg_out.payload.lock_state  = lock_state;
    msg_out.connector           = connectorId;
    link.write(&msg_out);
}

/* =========================================================================
 * send_keep_alive
 *
 * Keep-alive is not connector-specific — use connector = 0 (broadcast).
 * =========================================================================*/
void RemoteControlTX::send_keep_alive()
{
    // static int call_count = 0;
    // if (call_count++ < 3) {
    //     printf("[RCTX-C%d] send_keep_alive\n", connectorId);
    // }
    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload = McuToEverest_keep_alive_tag;
    msg_out.payload.keep_alive.time_stamp   = xTaskGetTickCount() * portTICK_PERIOD_MS;
    msg_out.payload.keep_alive.hw_type      = 0;
    msg_out.payload.keep_alive.hw_revision  = 0;
    strcpy(msg_out.payload.keep_alive.sw_version_string, VERSION_STRING);
    msg_out.connector = 0;  /* Broadcast — not tied to a specific connector */
    // printf("From RemoteControlTX::send_keep_alive (C%d instance)\n", connectorId);
    link.write(&msg_out);
}

static bool encodeOneUint32(pb_ostream_t *stream,
                             const pb_field_t *field,
                             void * const *arg)
{
    /* arg points to the uint32_t we want to encode                    */
    uint32_t v = *(const uint32_t *)(*arg);
    if (!pb_encode_tag_for_field(stream, field)) return false;
    if (!pb_encode_varint(stream, (uint64_t)v))  return false;
    return true;
}

void RemoteControlTX::send_temperature(uint16_t raw_adc_value, uint8_t /*sensor_index*/)
{
    /* Must be in scope for the entire synchronous pb_encode() call     */
    uint32_t value = (uint32_t)raw_adc_value;

    McuToEverest msg_out = McuToEverest_init_default;
    msg_out.which_payload = McuToEverest_temperature_tag;   /* tag 12  */
    msg_out.connector     = connectorId;                    /* 1 or 2  */

    msg_out.payload.temperature.temp.funcs.encode = &encodeOneUint32;
    msg_out.payload.temperature.temp.arg          = &value;
    // printf("From RemoteControlTX::send_temperature (C%d instance)\n", connectorId);
    link.write(&msg_out);
}   