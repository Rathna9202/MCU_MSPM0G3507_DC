// ControlPilot_HAL.h
//
// Dual-connector update:
//   - Lock motor functions now select hardware based on connector:
//       Connector 1 → LOCK_PWM_INST  (TIMA0/PA0) + LOCK_DIR  (PB6)
//       Connector 2 → LOCK2_PWM_INST (TIMG8/PA3) + LOCK2_DIR (PB7)
//   - Constructor starts both LOCK_PWM_INST and LOCK2_PWM_INST (once each).
//   - All other behaviour (CP PWM, ADC, CP_ENABLE) is unchanged.

#pragma once

#include "Adc.h"
#include "Gpio.h"
#include "ti_msp_dl_config.h"
#include "InterruptBase.h"
#include <stdio.h>

/* Which connector this HAL instance serves */
enum class CpConnector {
    CONNECTOR_1 = 0,   // CP PWM → TIMG0/CCP0 → PB10   ADC → PA27
    CONNECTOR_2 = 1    // CP PWM → TIMG0/CCP1 → PA13   ADC → PA26
};

/*
 * ControlPilot_HAL — one instance per connector.
 *
 * SysConfig pin assignment:
 *
 *   CP PWM timer  : CP3V3_INST (TIMG0) — shared, started once
 *     Connector 1 → CCP0 → PB10   (GPIO_CP3V3_C0_IDX = DL_TIMER_CC_0_INDEX)
 *     Connector 2 → CCP1 → PA13   (GPIO_CP3V3_C1_IDX = DL_TIMER_CC_1_INDEX)
 *
 *   CP_ENABLE     : PB24  (GPIO_GRP_0_CP_ENABLE_PORT / _PIN) — shared
 *
 *   Lock Connector 1:
 *     LOCK_PWM_INST  (TIMA0)  CCP0 → PA0   GPIO_LOCK_PWM_C0_IDX
 *     LOCK_DIR       → PB6    GPIO_GRP_0_LOCK_DIR
 *     LOCK_nSLEEP   → PA12   GPIO_GRP_0_LOCK_nSLEEP  (shared with C2)
 *     LOCK_nFAULT   → PA1    GPIO_GRP_0_LOCK_nFAULT   (read-only)
 *
 *   Lock Connector 2:
 *     LOCK2_PWM_INST (TIMG8)  CCP0 → PA3   GPIO_LOCK2_PWM_C0_IDX
 *     LOCK2_DIR      → PB7    GPIO_GRP_0_LOCK2_DIR
 *     LOCK_nSLEEP   → PA12   (shared)
 */
class ControlPilot_HAL : private InterruptBase {
public:
    ControlPilot_HAL(GPTIMER_Regs *_timer,
                     Adc          &_adc,
                     Gpio         *_cpEnable,
                     CpConnector   _connector);
    ~ControlPilot_HAL();

    void average(CpConnector conn,
                 float *cpLoArr, float *cpHiArr,
                 float &avgLo,   float &avgHi);

    void setPWM(float dc);
    bool readCPSignal();
    void enableCP();
    void disableCP();

    /* Lock motor — each function selects C1 or C2 hardware automatically */
    void lockMotorLock();
    void lockMotorUnlock();
    void lockMotorOff();

    float getCPHi()       { return cpHi; }
    float getCPLo()       { return cpLo; }
    float getSupply12V()  { return adc.getSupply12V(); }
    float getSupplyN12V() { return adc.getSupplyN12V(); }

    CpConnector getConnector() const { return connector; }

    void timerISR();

private:
    GPTIMER_Regs *timer;
    Adc          &adc;
    Gpio         *cpEnable;
    CpConnector   connector;

    float last_pwm_dc = 0.0f;
    float cpHi {0.0f};
    float cpLo {0.0f};
};