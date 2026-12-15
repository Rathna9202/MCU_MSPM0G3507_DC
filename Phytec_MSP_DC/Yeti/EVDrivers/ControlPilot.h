// ControlPilot.h
// IEC 61851-1 compliant Control Pilot — dual-connector aware.
//
// Each ControlPilot instance is constructed with a connector_id (1 or 2).
// All RemoteControlTX::send_*() calls from within this class pass that ID,
// so the host sees packets tagged with the correct connector field.

#ifndef SRC_EVDRIVERS_CONTROLPILOT_H_
#define SRC_EVDRIVERS_CONTROLPILOT_H_

#include "ControlPilot_HAL.h"
#include "PowerSwitch.h"
// #include "ADE7978.h"
// #include "Rcd.h"
#include "Gpio.h"
#include "ti_msp_dl_config.h"
#include <queue>
#include "Task.h"
#include "RemoteControlTX.h"
#include "DataTypes.h"

class RemoteControlRX;

class ControlPilot : public Task {
public:
    // connector_id: 1 = Connector 1, 2 = Connector 2
    ControlPilot(ControlPilot_HAL  &_control_pilot_hal,
                 RemoteControlTX   &_remote_tx,
                 PowerSwitch       &_power_switch,
                //  Rcd               &_rcd,
                //  ADE7978           &_power_meter,
                 int                connector_id = 1);

    virtual ~ControlPilot();

    void setRemoteControlRX(RemoteControlRX *rx);

    void pwm_on(float dc);
    void pwm_off();
    void pwm_F();
    void replug(unsigned int t);

    void allow_power_on(bool p);

    // Direct DC coil control — driven by an explicit CoilType_COIL_DC1/DC2
    // command from Everest (RemoteControlRX). This is intentionally separate
    // from allow_power_on()/power_on()/power_off(), which only ever drive
    // the AC coil via the CP state machine. Keeping them separate is what
    // stops an AC coil command from also toggling the DC relay (and vice
    // versa) for the same connector.
    void set_dc_coil(bool on);
    void set_pre_coil(bool on); 
    void connector_lock(bool lock);
    void rcd_enable();
    void rcd_disable();
    void set_over_current(bool o, uint32_t timeout);
    void set_three_phases(bool n);
    void setPWM(float dutyCycle);
    void enableCP();
    void disableCP();
    bool readCPSignal();
    float getCPLo();
    float getCPHi();
    void lockMotorOff();
    void lockMotorLock();
    void lockMotorUnlock();

    int  getConnectorId() const { return connector_id; }

    void main() override;
    
    // Fast-path notification for critical coil commands
    void notifyCoilCommand();
    TaskHandle_t getTaskHandle() const { return taskHandle; }

private:
    int               connector_id;    // 1 or 2 — stamped into every TX packet
    SemaphoreHandle_t state_mutex;
    TaskHandle_t      taskHandle {nullptr};

    ControlPilot_HAL &control_pilot_hal;
    RemoteControlTX  &remote_tx;
    PowerSwitch      &power_switch;
    // Rcd              &rcd;
    // ADE7978          &power_meter;
    RemoteControlRX  *remote_rx {nullptr};

    void enable();
    void disable();
    void run_state_machine();

    InternalCPState last_valid_state  {InternalCPState::A};
    int             invalid_cp_count  {0};

    InternalCPState current_state {InternalCPState::Disabled};
    InternalCPState last_state    {InternalCPState::Disabled};

    bool current_relais_state {false};
    bool last_relais_state    {false};

    bool     tesla_last_pwm_running  {false};
    uint32_t teslaPwmTimer           {0};
    bool     teslaPwmTimerStarted    {false};

    bool read_from_car(InternalCPState *cp);
    void power_on(bool threePhase);
    bool power_off();
    void check_lock();

    bool     overcurrent    {false};
    uint32_t oc_timeout_tick{0};
    uint32_t oc_timeout     {7000};

    bool is_voltage_in_range(float voltage, float center);

    void start_timer(uint32_t msecs);
    void stop_timer();
    bool timer_elapsed();

    uint32_t timer_countdown {0};
    uint32_t timer_tick      {0};
    TickType_t stateC_timer_tick  = 0;
    int        stateC_countdown   = 5;
    
    float cp_hi {0.0f};
    float cp_lo {0.0f};

    bool use_three_phase           {true};
    bool use_three_phase_confirmed {true};
    bool rcd_reclosing_allowed     {true};

    bool replugging_in_progress    {false};
    bool replugging_in_progress_F  {false};
    bool replugging_in_progress_HI {false};
    bool replugging_start          {false};
    int  replugging_timer_F        {0};
    int  replugging_timer_HI       {0};

    uint32_t lock_sw_off_Tick {0};
    float    pwm_duty_cycle   {0.0f};

    volatile bool pwm_running       {false};
    volatile bool last_pwm_running  {false};
    volatile bool power_on_allowed  {false};

    PpState last_pp_state    {PpState::PpState_STATE_NC};
    PpState current_pp_state {PpState::PpState_STATE_NC};

    // BUG FIX: ErrorFlags has no constructor so members were uninitialized.
    // rcd_selftest_failed, ventilation_not_available, connector_lock_failed
    // all appeared as 1 at boot because BSS/stack memory was never cleared.
    // Zero-initialize both structs here to guarantee a clean start.
    ErrorFlags error_flags      = {};
    ErrorFlags last_error_flags = {};

    bool last_power_on_allowed {false};

    // Deferred coil action flags — set inside run_state_machine() (under mutex),
    // consumed in main() AFTER xSemaphoreGive() so that the blocking vTaskDelay
    // inside switchOn/switchOff never runs while the mutex is held.
    bool pending_power_on    {false};
    bool pending_power_off   {false};
    bool pending_three_phase {false};

    // Set inside run_state_machine() whenever CP state is A or B (car
    // unplugged / plugged-but-not-ready). Consumed in main() the same way
    // as pending_power_off, but drives the DC coil directly via
    // PowerSwitch::setDcCoil() — independent of the AC pending_power_off
    // path — so the DC contactor is guaranteed open any time we're not in
    // C/D, regardless of what Everest last commanded via CoilType_COIL_DC1/2.
    bool pending_dc_off {false};
    bool pending_pre_off {false};
    uint8_t diode_fault_counter {0};
    static constexpr uint8_t DIODE_FAULT_THRESHOLD {3};

    TickType_t contactor_switch_tick {0};
    static constexpr uint32_t CONTACTOR_BLANK_MS {500};

    float   last_cp_lo          {0.0f};
    uint8_t cp_lo_stable_count  {0};
    static constexpr uint8_t CP_LO_STABLE_THRESHOLD {3};
    static constexpr float   CP_LO_STABLE_TOLERANCE {0.5f};
    
    // RCD GPIO pins for polling
    // Gpio rcd1_errorin;  // Connector 1 RCD error pin (PB5)
    // Gpio rcd2_errorin;  // Connector 2 RCD error pin (PB8)
};

#endif // SRC_EVDRIVERS_CONTROLPILOT_H_