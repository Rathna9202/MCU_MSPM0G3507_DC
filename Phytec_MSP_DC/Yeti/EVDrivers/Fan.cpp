// Fan.cpp
// 4-channel fan controller (PWM speed control only)
//
// Hardware:
//   FAN_1_2_PWM (TIMG6):
//     - Channel 0 (PB2)  → Fan 1
//     - Channel 1 (PB11) → Fan 2
//   FAN_3_4_PWM (TIMG7):
//     - Channel 0 (PA28) → Fan 3
//     - Channel 1 (PA4)  → Fan 4
//
// Power source: The fans receive power through the AC/DC relay circuits
// controlled by PowerSwitch. When AC or DC coils are energized and the
// relays close, power flows to the fans. This class only controls PWM
// duty cycle (fan speed), not the power enable.
//
// Therefore:
//   - Fans will NOT spin if PowerSwitch AC/DC coils are de-energized (relays open)
//   - Fans WILL spin at the set PWM duty cycle when AC/DC coils are energized (relays closed)

// #include "baremetal_errno_stub.h"  // MUST be first
#include "Fan.h"
#include "ti_msp_dl_config.h"
#include "ti/driverlib/dl_timerg.h"
#include "ti/driverlib/dl_gpio.h"

#include "MgmtLink.h"

#define FAN_DBG(fmt, ...) \
    do { MgmtLink* _ml = MgmtLink::getInstance(); \
         if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)

#define DEBUG_PRINT(fmt, ...) \
    do { } while (0)

// Static member initialization
uint8_t Fan::s_dutyCycle[5] = {0, 0, 0, 0, 0};  // [0]=unused, [1-4]=fans

// ---------------------------------------------------------------------------
// init — Initialize PWM timers
//
// Sets up the PWM timers with 0% duty cycle initially. The PWM timers are
// already configured by SYSCFG_DL_FAN_1_2_PWM_init() and 
// SYSCFG_DL_FAN_3_4_PWM_init() in ti_msp_dl_config.c.
//
// Note: Fans will not physically spin until PowerSwitch energizes AC/DC coils
// to close the relays and provide power to the fans.
// ---------------------------------------------------------------------------
void Fan::init()
{
    FAN_DBG("[FAN] Initializing fan controller...\n");
    
    // Ensure timer clock is enabled
    DL_Timer_stopCounter(FAN_1_2_PWM_INST);
    DL_Timer_stopCounter(FAN_3_4_PWM_INST);
    
    DL_Timer_setLoadValue(FAN_1_2_PWM_INST, PWM_PERIOD);
    DL_Timer_setLoadValue(FAN_3_4_PWM_INST, PWM_PERIOD);
    
    // Ensure output direction is set (should be done in SYSCFG but double-check)
    // DL_TimerG_setCCPDirection(FAN_1_2_PWM_INST, DL_TIMER_CC0_OUTPUT | DL_TIMER_CC1_OUTPUT);
    // DL_TimerG_setCCPDirection(FAN_3_4_PWM_INST, DL_TIMER_CC0_OUTPUT | DL_TIMER_CC1_OUTPUT);
    
    // Set all fans to 0% duty cycle initially
    DL_TimerG_setCaptureCompareValue(FAN_1_2_PWM_INST, 0, DL_TIMER_CC_0_INDEX);  // Fan 1
    DL_TimerG_setCaptureCompareValue(FAN_1_2_PWM_INST, 0, DL_TIMER_CC_1_INDEX);  // Fan 2
    DL_TimerG_setCaptureCompareValue(FAN_3_4_PWM_INST, 0, DL_TIMER_CC_0_INDEX);  // Fan 3
    DL_TimerG_setCaptureCompareValue(FAN_3_4_PWM_INST, 0, DL_TIMER_CC_1_INDEX);  // Fan 4
    
    // Start the PWM timers
    DL_TimerG_startCounter(FAN_1_2_PWM_INST);
    DL_TimerG_startCounter(FAN_3_4_PWM_INST);
    
    // FAN_DBG("[FAN] PWM timers started: TIMG6 (Fans 1&2), TIMG7 (Fans 3&4)\n");
    // FAN_DBG("[FAN] All fans initialized at 0%% duty cycle\n");
}

// ---------------------------------------------------------------------------
// dutyCycleToCompareValue — Convert percentage (0-100) to timer value
// ---------------------------------------------------------------------------
uint32_t Fan::dutyCycleToCompareValue(uint8_t dutyCycle)
{
    if (dutyCycle > 100) {
        dutyCycle = 100;
    }
    
    // PWM_PERIOD is the timer load value (default 1000)
    // Duty cycle = (compare_value / period) * 100
    // Therefore: compare_value = (dutyCycle * period) / 100
    return (static_cast<uint32_t>(dutyCycle) * PWM_PERIOD) / 100;
}

// ---------------------------------------------------------------------------
// setDutyCycle — Set PWM duty cycle for a specific fan (1-4)
//
// fanId: 1-4
// dutyCycle: 0-100 (percentage)
// Returns: true on success, false if fanId invalid
//
// Note: This only sets the PWM duty cycle (target fan speed). The fan will
// only physically spin if PowerSwitch has energized the AC or DC coils to
// close the relays and provide power to the fans.
// ---------------------------------------------------------------------------
bool Fan::setDutyCycle(uint8_t fanId, uint8_t dutyCycle)
{
    if (fanId < 1 || fanId > 4) {
        return false;
    }
    
    if (dutyCycle > 100) {
        dutyCycle = 100;
    }
    
    uint32_t compareValue = dutyCycleToCompareValue(dutyCycle);
    
    switch (fanId) {
        case 1:  // FAN_1_2_PWM Channel 0
            // FAN_DBG("[FAN] Fan %d -> %d%% (CMP=%u)\n", fanId, dutyCycle, compareValue);
            DL_TimerG_setCaptureCompareValue(FAN_1_2_PWM_INST, compareValue, DL_TIMER_CC_0_INDEX);
            // Ensure timer is running
            DL_TimerG_startCounter(FAN_1_2_PWM_INST);
            break;
            
        case 2:  // FAN_1_2_PWM Channel 1
            // FAN_DBG("[FAN] Fan %d -> %d%% (CMP=%u)\n", fanId, dutyCycle, compareValue);
            DL_TimerG_setCaptureCompareValue(FAN_1_2_PWM_INST, compareValue, DL_TIMER_CC_1_INDEX);
            // Ensure timer is running
            DL_TimerG_startCounter(FAN_1_2_PWM_INST);
            break;
            
        case 3:  // FAN_3_4_PWM Channel 0
            // FAN_DBG("[FAN] Fan %d -> %d%% (CMP=%u)\n", fanId, dutyCycle, compareValue);
            DL_TimerG_setCaptureCompareValue(FAN_3_4_PWM_INST, compareValue, DL_TIMER_CC_0_INDEX);
            // Ensure timer is running
            DL_TimerG_startCounter(FAN_3_4_PWM_INST);
            break;
            
        case 4:  // FAN_3_4_PWM Channel 1
            // FAN_DBG("[FAN] Fan %d -> %d%% (CMP=%u)\n", fanId, dutyCycle, compareValue);
            DL_TimerG_setCaptureCompareValue(FAN_3_4_PWM_INST, compareValue, DL_TIMER_CC_1_INDEX);
            // Ensure timer is running
            DL_TimerG_startCounter(FAN_3_4_PWM_INST);
            break;
    }
    
    s_dutyCycle[fanId] = dutyCycle;
    
    return true;
}

// ---------------------------------------------------------------------------
// getDutyCycle — Get current duty cycle for a specific fan (1-4)
// ---------------------------------------------------------------------------
uint8_t Fan::getDutyCycle(uint8_t fanId)
{
    if (fanId < 1 || fanId > 4) {
        return 0;
    }
    
    return s_dutyCycle[fanId];
}

// ---------------------------------------------------------------------------
// allOff — Turn off all fans (set all PWM to 0%)
// ---------------------------------------------------------------------------
void Fan::allOff()
{
    // Set all PWM duty cycles to 0%
    setDutyCycle(1, 0);
    setDutyCycle(2, 0);
    setDutyCycle(3, 0);
    setDutyCycle(4, 0);
    
    DEBUG_PRINT("All fans PWM set to 0%%\n");
}

// ---------------------------------------------------------------------------
// startPWM — Start both PWM timers
// ---------------------------------------------------------------------------
void Fan::startPWM()
{
    DL_TimerG_startCounter(FAN_1_2_PWM_INST);
    DL_TimerG_startCounter(FAN_3_4_PWM_INST);
    DEBUG_PRINT("Fan PWM timers started\n");
}

// ---------------------------------------------------------------------------
// stopPWM — Stop both PWM timers
// ---------------------------------------------------------------------------
void Fan::stopPWM()
{
    DL_TimerG_stopCounter(FAN_1_2_PWM_INST);
    DL_TimerG_stopCounter(FAN_3_4_PWM_INST);
    DEBUG_PRINT("Fan PWM timers stopped\n");
}

// ---------------------------------------------------------------------------
// printStatus — Print current timer and PWM status for debugging
// ---------------------------------------------------------------------------
void Fan::printStatus()
{    
    // Check if timers are running
    bool timg6_running = (FAN_1_2_PWM_INST->COUNTERREGS.CTRCTL & GPTIMER_CTRCTL_EN_MASK) != 0;
    bool timg7_running = (FAN_3_4_PWM_INST->COUNTERREGS.CTRCTL & GPTIMER_CTRCTL_EN_MASK) != 0;
    
    FAN_DBG("[FAN] TIMG6 (Fans 1&2): %s\n", timg6_running ? "RUNNING" : "STOPPED");
    FAN_DBG("[FAN] TIMG7 (Fans 3&4): %s\n", timg7_running ? "RUNNING" : "STOPPED");
    
    // Get current compare values
    uint32_t cmp1 = DL_TimerG_getCaptureCompareValue(FAN_1_2_PWM_INST, DL_TIMER_CC_0_INDEX);
    uint32_t cmp2 = DL_TimerG_getCaptureCompareValue(FAN_1_2_PWM_INST, DL_TIMER_CC_1_INDEX);
    uint32_t cmp3 = DL_TimerG_getCaptureCompareValue(FAN_3_4_PWM_INST, DL_TIMER_CC_0_INDEX);
    uint32_t cmp4 = DL_TimerG_getCaptureCompareValue(FAN_3_4_PWM_INST, DL_TIMER_CC_1_INDEX);
    
    // Get load values (period)
    uint32_t load6 = DL_TimerG_getLoadValue(FAN_1_2_PWM_INST);
    uint32_t load7 = DL_TimerG_getLoadValue(FAN_3_4_PWM_INST);
    
    // FAN_DBG("[FAN] TIMG6 Load: %u (freq ~%u Hz)\n", load6, (load6 > 0) ? (32000000 / (load6 + 1)) : 0);
    // FAN_DBG("[FAN] TIMG7 Load: %u (freq ~%u Hz)\n", load7, (load7 > 0) ? (32000000 / (load7 + 1)) : 0);
}
