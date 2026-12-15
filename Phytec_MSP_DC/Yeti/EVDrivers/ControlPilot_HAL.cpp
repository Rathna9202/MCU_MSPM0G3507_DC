/*
 * ControlPilot_HAL.cpp
 *
 * Dual-connector update (lock motor):
 *
 *   Connector 1 Lock:
 *     LOCK_PWM_INST  (TIMA0)  CCP0 → PA0   GPIO_LOCK_PWM_C0_IDX
 *     LOCK_DIR       → PB6    GPIO_GRP_0_LOCK_DIR_PORT / _PIN
 *
 *   Connector 2 Lock:
 *     LOCK2_PWM_INST (TIMG8)  CCP0 → PA3   GPIO_LOCK2_PWM_C0_IDX
 *     LOCK2_DIR      → PB7    GPIO_GRP_0_LOCK2_DIR_PORT / _PIN
 *
 *   Shared:
 *     LOCK_nSLEEP → PA12  GPIO_GRP_0_LOCK_nSLEEP_PORT / _PIN
 *
 * All CP PWM, ADC and CP_ENABLE logic is unchanged from the original.
 */

// #include "baremetal_errno_stub.h"  // MUST be first
#include "../EVTasks/MainTask.h"

#include <vector>
#include <functional>
#include <iostream>

#include "ControlPilot_HAL.h"
#include <ti/driverlib/dl_timer.h>
#include "Adc.h"

#define LOCK_PWM_DUTY_PERCENT   50   /* 50 % duty for both lock motors */

/* CP3V3 (TIMG0) is shared between both HAL instances — start only once */
static bool s_cpTimerStarted   = false;
/* Lock timers — start each only once */
static bool s_lock1TimerStarted = false;
static bool s_lock2TimerStarted = false;

/* =========================================================================
 * Constructor
 * =========================================================================*/
ControlPilot_HAL::ControlPilot_HAL(GPTIMER_Regs *_timer,
                                   Adc          &_adc,
                                   Gpio         *_cpEnable,
                                   CpConnector   _connector)
    : timer(_timer),
      adc(_adc),
      cpEnable(_cpEnable),
      connector(_connector)
{
    /* ── CP PWM timer (TIMG0) — shared, start once ─────────────────────── */
    if (!s_cpTimerStarted) {
        DL_Timer_startCounter(timer);
        DL_Timer_enableInterrupt(timer, DL_TIMER_IIDX_ZERO);
        DL_Timer_enableInterrupt(timer, DL_TIMER_CC_0_INDEX);
        DL_Timer_enableInterrupt(timer, DL_TIMER_CC_1_INDEX);
        s_cpTimerStarted = true;
        // DEBUG_PRINT("[CP_HAL C%d] TIMG0 started\n", (int)connector + 1);
    }

    if (cpEnable) disableCP();

    /* ── Lock PWM timers ────────────────────────────────────────────────── */
    if (!s_lock1TimerStarted) {
        DL_Timer_startCounter(LOCK_PWM_INST);   /* TIMA0 → PA0 */
        s_lock1TimerStarted = true;
        // DEBUG_PRINT("[CP_HAL] LOCK1 TIMA0 started\n");
    }
    if (!s_lock2TimerStarted) {
        DL_Timer_startCounter(LOCK2_PWM_INST);  /* TIMG8 → PA3 */
        s_lock2TimerStarted = true;
        // DEBUG_PRINT("[CP_HAL] LOCK2 TIMG8 started\n");
    }

    // delay_cycles(3200000UL);  /* ~100 ms startup settle */
    // CRITICAL FIX: Split 100ms busy-wait into chunks with watchdog feeding
    // Original: 3.2M iterations without watchdog → could cause reset
    // Fixed: Feed watchdog every 320K iterations (~10ms chunks)
    DL_WWDT_restart(WWDT0);             // feed before blocking
    for (volatile uint32_t d = 0; d < 3200000UL; d++) {
        if (d % 320000 == 0) {
            DL_WWDT_restart(WWDT0);  // Feed every ~10ms during 100ms settle
        }
        __NOP();
    }
    DL_WWDT_restart(WWDT0);  
    
    // DEBUG_PRINT("[CP_HAL C%d] Initialized\n", (int)connector + 1);
}

ControlPilot_HAL::~ControlPilot_HAL()
{
    setPWM(0.0f);
    lockMotorOff();
}

/* =========================================================================
 * setPWM — drives this connector's CP channel only
 *   Connector 1 → GPIO_CP3V3_C0_IDX (DL_TIMER_CC_0_INDEX) → PB10
 *   Connector 2 → GPIO_CP3V3_C1_IDX (DL_TIMER_CC_1_INDEX) → PA13
 * =========================================================================*/
void ControlPilot_HAL::setPWM(float dc)
{
    if (dc < 0.0f) dc = 0.0f;
    if (dc > 1.0f) dc = 1.0f;
    last_pwm_dc = dc;

    uint32_t period_ticks = 32000;
    uint32_t duty_ticks   = static_cast<uint32_t>(dc * period_ticks);

    DL_TIMER_CC_INDEX cc = (connector == CpConnector::CONNECTOR_1)
                         ? GPIO_CP3V3_C0_IDX   /* DL_TIMER_CC_0_INDEX → PB10 */
                         : GPIO_CP3V3_C1_IDX;  /* DL_TIMER_CC_1_INDEX → PA13 */

    DL_Timer_setLoadValue(timer, period_ticks);
    DL_Timer_setCaptureCompareValue(timer, duty_ticks, cc);
    DL_Timer_setCounterMode(timer, DL_TIMER_COUNT_MODE_UP);
    DL_Timer_setTimerCount(timer, 0);
}

/* =========================================================================
 * Helpers
 * =========================================================================*/
static void delay_us(uint32_t us)
{
    uint32_t cycles = 48u * us;
    while (cycles--) __NOP();
}

/* =========================================================================
 * average — sanity-check and log CP samples, return averages
 * =========================================================================*/
void ControlPilot_HAL::average(CpConnector conn,
                               float *cpLoArr, float *cpHiArr,
                               float &avgLo,   float &avgHi)
{
    const int n = Adc::AVG;

    // printf("[CP_HAL DBG C%d] cpLoArr slots: ", (int)conn + 1);
    // for (int i = 0; i < n; i++) printf("[%d]=%.2f ", i, cpLoArr[i]);
    // printf("\n");

    // printf("[CP_HAL DBG C%d] cpHiArr slots: ", (int)conn + 1);
    // for (int i = 0; i < n; i++) printf("[%d]=%.2f ", i, cpHiArr[i]);
    // printf("\n");

    avgLo = avgHi = 0.0f;
    for (int i = 0; i < n; i++) { avgLo += cpLoArr[i]; avgHi += cpHiArr[i]; }
    avgLo /= (float)n;
    avgHi /= (float)n;

    // printf("[CP_HAL DBG C%d] avgHi=%.2f  avgLo=%.2f\n",
    //        (int)conn + 1, avgHi, avgLo);

    // if (avgHi < -5.0f)
    //     printf("[CP_HAL WARN C%d] avgHi=%.2f is negative — "
    //            "check divider constants\n", (int)conn + 1, avgHi);
    // if (avgHi > 14.0f)
    //     printf("[CP_HAL WARN C%d] avgHi=%.2f > +14V — "
    //            "ADC saturated or wrong channel\n", (int)conn + 1, avgHi);
    // if (avgLo > -5.0f && avgLo < 5.0f)
    //     printf("[CP_HAL WARN C%d] avgLo=%.2f near 0V — "
    //            "expected ~-12V when idle\n", (int)conn + 1, avgLo);

    // printf("[CP_HAL C%d] cp_hi=%.2f  cp_lo=%.2f\n",
    //        (int)conn + 1, avgHi, avgLo);
}

/* =========================================================================
 * readCPSignal — triggers ADC burst for this connector's channel
 * =========================================================================*/
bool ControlPilot_HAL::readCPSignal()
{
    float cpLoArr1[Adc::AVG], cpHiArr1[Adc::AVG];
    float cpLoArr2[Adc::AVG], cpHiArr2[Adc::AVG];
    float avgLo = 0.0f, avgHi = 0.0f;

    // printf("[CP_HAL DBG C%d] >>> readCPSignal ENTER\n", (int)connector + 1);

    if (connector == CpConnector::CONNECTOR_1) {
        /* Connector 1 — ADC PA27 (ADC12_0_ADCMEM_EVSE_CP_IN_ADC / MEM_IDX_0) */
        adc.triggerEvseCPLo();
        adc.processSamples(CpChannel::C0);
        delay_us(100);
        adc.triggerEvseCPHi();
        adc.processSamples(CpChannel::C0);
        delay_us(100);
        adc.getEvseCPLo(cpLoArr1);
        adc.getEvseCPHi(cpHiArr1);
        average(CpConnector::CONNECTOR_1, cpLoArr1, cpHiArr1, avgLo, avgHi);

    } else if (connector == CpConnector::CONNECTOR_2) {
        /* Connector 2 — ADC PA26 (ADC12_0_ADCMEM_EVSE_CP_IN_ADC2 / MEM_IDX_1) */
        adc.triggerEvseCPLo_C1();
        adc.processSamples(CpChannel::C1);
        delay_us(100);
        adc.triggerEvseCPHi_C1();
        adc.processSamples(CpChannel::C1);
        delay_us(100);
        adc.getEvseCPLo_C1(cpLoArr2);
        adc.getEvseCPHi_C1(cpHiArr2);
        average(CpConnector::CONNECTOR_2, cpLoArr2, cpHiArr2, avgLo, avgHi);

    } else {
        // printf("[CP_HAL] Unknown connector\n");
        return false;
    }

    cpLo = avgLo;
    cpHi = avgHi;
    return true;
}

/* =========================================================================
 * CP enable / disable
 * =========================================================================*/
void ControlPilot_HAL::enableCP()  { if (cpEnable) cpEnable->set(); }
void ControlPilot_HAL::disableCP() { if (cpEnable) cpEnable->reset(); }

/* =========================================================================
 * Lock motor — Connector 1 uses TIMA0/PA0 + PB6
 *              Connector 2 uses TIMG8/PA3 + PB7
 *              nSLEEP (PA12) is shared by both
 * =========================================================================*/

void ControlPilot_HAL::lockMotorLock()
{
    // DEBUG_PRINT("[CP_HAL C%d] lockMotorLock\n", (int)connector + 1);

    /* Wake the motor driver — nSLEEP HIGH (shared) */
    DL_GPIO_setPins(GPIO_GRP_0_LOCK_nSLEEP_PORT, GPIO_GRP_0_LOCK_nSLEEP_PIN);

    if (connector == CpConnector::CONNECTOR_1) {
        /* DIR HIGH → lock direction on C1 motor (PB6) */
        DL_GPIO_setPins(GPIO_GRP_0_LOCK_DIR_PORT, GPIO_GRP_0_LOCK_DIR_PIN);
        /* 50 % duty on TIMA0/PA0 */
        uint32_t period  = DL_Timer_getLoadValue(LOCK_PWM_INST);
        uint32_t compare = (period * LOCK_PWM_DUTY_PERCENT) / 100;
        DL_Timer_setCaptureCompareValue(LOCK_PWM_INST, compare,
                                        GPIO_LOCK_PWM_C0_IDX);
    } else {
        /* DIR HIGH → lock direction on C2 motor (PB7) */
        DL_GPIO_setPins(GPIO_GRP_0_LOCK2_DIR_PORT, GPIO_GRP_0_LOCK2_DIR_PIN);
        /* 50 % duty on TIMG8/PA3 */
        uint32_t period  = DL_Timer_getLoadValue(LOCK2_PWM_INST);
        uint32_t compare = (period * LOCK_PWM_DUTY_PERCENT) / 100;
        DL_Timer_setCaptureCompareValue(LOCK2_PWM_INST, compare,
                                        GPIO_LOCK2_PWM_C0_IDX);
    }

    // DEBUG_PRINT("[CP_HAL C%d] Motor LOCKED\n", (int)connector + 1);
}

void ControlPilot_HAL::lockMotorUnlock()
{
    // DEBUG_PRINT("[CP_HAL C%d] lockMotorUnlock\n", (int)connector + 1);

    /* Wake the motor driver — nSLEEP HIGH (shared) */
    DL_GPIO_setPins(GPIO_GRP_0_LOCK_nSLEEP_PORT, GPIO_GRP_0_LOCK_nSLEEP_PIN);

    if (connector == CpConnector::CONNECTOR_1) {
        /* DIR LOW → unlock direction on C1 motor (PB6) */
        DL_GPIO_clearPins(GPIO_GRP_0_LOCK_DIR_PORT, GPIO_GRP_0_LOCK_DIR_PIN);
        uint32_t period  = DL_Timer_getLoadValue(LOCK_PWM_INST);
        uint32_t compare = (period * LOCK_PWM_DUTY_PERCENT) / 100;
        DL_Timer_setCaptureCompareValue(LOCK_PWM_INST, compare,
                                        GPIO_LOCK_PWM_C0_IDX);
    } else {
        /* DIR LOW → unlock direction on C2 motor (PB7) */
        DL_GPIO_clearPins(GPIO_GRP_0_LOCK2_DIR_PORT, GPIO_GRP_0_LOCK2_DIR_PIN);
        uint32_t period  = DL_Timer_getLoadValue(LOCK2_PWM_INST);
        uint32_t compare = (period * LOCK_PWM_DUTY_PERCENT) / 100;
        DL_Timer_setCaptureCompareValue(LOCK2_PWM_INST, compare,
                                        GPIO_LOCK2_PWM_C0_IDX);
    }

    // DEBUG_PRINT("[CP_HAL C%d] Motor UNLOCKED\n", (int)connector + 1);
}

void ControlPilot_HAL::lockMotorOff()
{
    // DEBUG_PRINT("[CP_HAL C%d] lockMotorOff\n", (int)connector + 1);

    if (connector == CpConnector::CONNECTOR_1) {
        /* 0 % duty → C1 motor coasts */
        DL_Timer_setCaptureCompareValue(LOCK_PWM_INST, 0, GPIO_LOCK_PWM_C0_IDX);
    } else {
        /* 0 % duty → C2 motor coasts */
        DL_Timer_setCaptureCompareValue(LOCK2_PWM_INST, 0, GPIO_LOCK2_PWM_C0_IDX);
    }

    /* nSLEEP LOW → driver sleep (saves power) — shared */
    DL_GPIO_clearPins(GPIO_GRP_0_LOCK_nSLEEP_PORT, GPIO_GRP_0_LOCK_nSLEEP_PIN);
}