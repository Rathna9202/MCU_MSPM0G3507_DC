// /*
//  * Rcd.cpp — per-connector RCD instance
//  *
//  * Dual-connector update:
//  *   Connector 1 pins (from ti_msp_dl_config.h):
//  *     RCD_TEST     → PA9   GPIO_GRP_0_RCD_TEST_PORT  / GPIO_GRP_0_RCD_TEST_PIN
//  *     RCD_DC_ERROR → PB5   GPIO_GRP_0_RCD_DC_ERROR_PORT / _PIN
//  *
//  *   Connector 2 pins (NEW — from ti_msp_dl_config.h):
//  *     RCD2_TEST    → PB9   GPIO_GRP_0_RCD2_TEST_PORT / GPIO_GRP_0_RCD2_TEST_PIN
//  *     RCD2_DC_ERROR→ PB8   GPIO_GRP_0_RCD2_DC_ERROR_PORT / _PIN
//  *
//  *   Shared RCD timer:
//  *     RCD_PWM_IN_INST (TIMG12) CCP0 → PB13
//  *     Started only once (static flag).
//  *
//  *   GPIOB ISR dispatches PB5 → rcd1, PB8 → rcd2.
//  *   Each instance emergency-switches only its own PowerSwitch.
//  *
//  * getRcdFired() updated to read the correct error pin per connector.
//  */

// #include "baremetal_errno_stub.h"  // MUST be first

// #include <vector>
// #include <functional>
// #include <iostream>
// #include "../EVTasks/MainTask.h"

// #include "Rcd.h"
// #include "ti/driverlib/dl_gpio.h"
// #include "ti/driverlib/dl_timerg.h"
// #include "ti/driverlib/m0p/dl_interrupt.h"
// #include <ti_msp_dl_config.h>
// #include "FreeRTOS.h"
// #include "task.h"
// #include <stdio.h>

// /* ── Global RCD instance pointers used by the GPIOB ISR ──────────────────
//  * Both are set by their respective Rcd constructors.
//  * The ISR calls GpioInterruptCallback() on whichever matches the fired pin.
//  * -------------------------------------------------------------------------*/
// static Rcd *s_rcd1_instance = nullptr;  /* Connector 1 — PB5 */
// static Rcd *s_rcd2_instance = nullptr;  /* Connector 2 — PB8 */

// /* RCD_PWM_IN_INST (TIMG12) shared — start only once */
// static bool s_rcdTimerStarted = false;

// /* =========================================================================
//  * GROUP1_IRQHandler — GPIOB interrupt handler (FIXED NAMING)
//  * 
//  * On MSPM0G350X, GPIOB interrupts are routed to GROUP1_IRQHandler,
//  * not GPIOB_IRQHandler. This was causing interrupts to go unhandled!
//  * 
//  * Connector 1: PB5  (GPIO_GRP_0_RCD_DC_ERROR_PIN  = DL_GPIO_PIN_5)
//  * Connector 2: PB8  (GPIO_GRP_0_RCD2_DC_ERROR_PIN = DL_GPIO_PIN_8)
//  * =========================================================================*/
// extern "C" void GROUP1_IRQHandler(void)
// {
//     // RCD DISABLED FOR DEBUGGING - Just clear the interrupt
//     uint32_t status = DL_GPIO_getEnabledInterruptStatus(GPIOB,
//                         GPIO_GRP_0_RCD_DC_ERROR_PIN |
//                         GPIO_GRP_0_RCD2_DC_ERROR_PIN);
//     DL_GPIO_clearInterruptStatus(GPIOB, status);
    
//     // Original RCD handling commented out
//     // if ((status & GPIO_GRP_0_RCD_DC_ERROR_PIN) && s_rcd1_instance)
//     //     s_rcd1_instance->GpioInterruptCallback(GPIO_GRP_0_RCD_DC_ERROR_PIN);
//     // if ((status & GPIO_GRP_0_RCD2_DC_ERROR_PIN) && s_rcd2_instance)
//     //     s_rcd2_instance->GpioInterruptCallback(GPIO_GRP_0_RCD2_DC_ERROR_PIN);
// }

// /* =========================================================================
//  * TIMA1_IRQHandler (RCD_PWM_IN_INST) — RCD PWM capture timer ISR
//  *
//  * TEMPORARY DIAGNOSTIC VERSION: Minimal ISR to test if this is causing hangs
//  * =========================================================================*/

// /* Debug counters for ISR monitoring */
// volatile uint32_t g_tima1_isr_count = 0;
// volatile uint32_t g_tima1_capture_count = 0;
// volatile uint32_t g_tima1_overflow_count = 0;
// volatile uint32_t g_tima1_last_status = 0;

// extern "C" void TIMA1_IRQHandler(void)
// {
//     g_tima1_isr_count++;
    
//     uint32_t status = DL_TimerG_getPendingInterrupt(RCD_PWM_IN_INST);
//     g_tima1_last_status = status;
    
//     /* Clear ALL pending interrupts FIRST to prevent ISR storm */
//     DL_TimerG_clearInterruptStatus(RCD_PWM_IN_INST, status);

//     /* TEMPORARILY DISABLED: Don't call callbacks to isolate the issue
//     if (status & (DL_TIMERG_INTERRUPT_CC0_UP_EVENT | 
//                   DL_TIMERG_INTERRUPT_CC0_DN_EVENT)) {
//         g_tima1_capture_count++;
//         if (s_rcd1_instance)
//             s_rcd1_instance->TimerCaptureCallback();
//         if (s_rcd2_instance)
//             s_rcd2_instance->TimerCaptureCallback();
//     }

//     if (status & DL_TIMERG_INTERRUPT_OVERFLOW_EVENT) {
//         g_tima1_overflow_count++;
//         if (s_rcd1_instance)
//             s_rcd1_instance->TimerOverflowCallback();
//         if (s_rcd2_instance)
//             s_rcd2_instance->TimerOverflowCallback();
//     }
//     */
    
//     /* Just count for now */
//     if (status & (DL_TIMERG_INTERRUPT_CC0_UP_EVENT | 
//                   DL_TIMERG_INTERRUPT_CC0_DN_EVENT)) {
//         g_tima1_capture_count++;
//     }
//     if (status & DL_TIMERG_INTERRUPT_OVERFLOW_EVENT) {
//         g_tima1_overflow_count++;
//     }
// }

// /* =========================================================================
//  * Constructor
//  * =========================================================================*/
// Rcd::Rcd(Gpio         &_testout,
//          Gpio         &_errorin,
//          Gpio         &_pwmin,
//          GPTIMER_Regs *_pwmTimer,
//          PowerSwitch  *_powerSwitch,
//          uint8_t       _connectorId)
//     : connectorId(_connectorId),
//       testout(_testout),
//       errorin(_errorin),
//       pwmin(_pwmin),
//       pwmTimer(_pwmTimer),
//       powerSwitch(_powerSwitch),
//       isrLastRising(0), isrRising(0), isrFalling(0),
//       isrPwmPeriod(0), isrPwmDutyCyclePercent(0.0f),
//       isrPwmUpdated(false), isrPwmUpdateTimeout(0),
//       isrRcdTestModeError(false), isrRcdEnabled(false),
//       isrRcdActive(false), isrRcdFired(false)
// {
//     /* Store error pin info for GpioInterruptCallback() dispatch */
//     rcd_dc_errorin_gpio_port    = errorin.getPort();
//     rcd_dc_errorin_gpio_pinMask = errorin.getPinMask();

//     /* Register this instance so GPIOB_IRQHandler can find it */
//     if (connectorId == 1)
//         s_rcd1_instance = this;
//     else
//         s_rcd2_instance = this;

//     testout.set();  /* HIGH = no self-test in progress */

//     residualCurrentPercentPerMa = 2.0f;
//     expectedPwmPeriod = 96000 / 8;  /* 96 MHz / 8 kHz */

//     /* ── Start the shared RCD timer (TIMG12) only once ─────────────────── */
//     if (!s_rcdTimerStarted) {
//         DL_TimerG_enableInterrupt(
//             RCD_PWM_IN_INST,
//             DL_TIMERG_INTERRUPT_CC0_DN_EVENT  |  /* falling-edge capture */
//             DL_TIMERG_INTERRUPT_CC0_UP_EVENT  |  /* rising-edge  capture */
//             DL_TIMERG_INTERRUPT_OVERFLOW_EVENT   /* timer overflow       */
//         );
//         NVIC_EnableIRQ(RCD_PWM_IN_INST_INT_IRQN);  /* TIMG12_INT_IRQn */
//         DL_Timer_startCounter(pwmTimer);
//         s_rcdTimerStarted = true;
//         DEBUG_PRINT("[RCD C%d] TIMG12 timer started\n", connectorId);
//     } else {
//         DEBUG_PRINT("[RCD C%d] TIMG12 already running — sharing\n", connectorId);
//     }

//     /* ── Enable interrupt on this instance's error GPIO ────────────────── */
//     DL_GPIO_clearInterruptStatus(rcd_dc_errorin_gpio_port,
//                                  rcd_dc_errorin_gpio_pinMask);
//     DL_GPIO_enableInterrupt(rcd_dc_errorin_gpio_port,
//                             rcd_dc_errorin_gpio_pinMask);
//     NVIC_EnableIRQ(GPIOB_INT_IRQn);

//     DEBUG_PRINT("[RCD C%d] Constructed OK\n", connectorId);
// }

// Rcd::~Rcd() {}

// /* =========================================================================
//  * executeSelfTest
//  * =========================================================================*/
// bool Rcd::executeSelfTest()
// {
//     deactivate();
//     testout.set();
//     vTaskDelay(pdMS_TO_TICKS(100));
//     testout.reset();
//     vTaskDelay(pdMS_TO_TICKS(100));
//     testout.set();

//     int   countResCurrent = 5;
//     float c = 0.0f;

//     for (int i = 0; i < 100; ++i) {
//         vTaskDelay(pdMS_TO_TICKS(100));
//         c = getResidualCurrent();
//         if (c > 10.0f && countResCurrent > 0) countResCurrent--;
//         if (countResCurrent == 0 && c < 0.2f && !errorin.read()) break;
//     }

//     bool success = true;
//     if (c > 0.2f)             success = false;
//     if (countResCurrent > 0)  success = false;
//     if (!isrRcdTestModeError) success = false;
//     return success;
// }

// float Rcd::getResidualCurrent()
// {
//     // Simple float read - atomic on Cortex-M0+ (32-bit aligned)
//     float val = isrPwmDutyCyclePercent / residualCurrentPercentPerMa;
//     return val;
// }

// /* =========================================================================
//  * Timer ISR callbacks (called from TIMG12_IRQHandler)
//  * =========================================================================*/
// void Rcd::TimerOverflowCallback()
// {
//     if (isrPwmUpdateTimeout == 0) {
//         isrPwmUpdateTimeout    = 10;
//         isrPwmDutyCyclePercent = 0.0f;
//     }
//     if (!isrPwmUpdated) isrPwmUpdateTimeout--;
//     isrPwmUpdated = false;
// }

// void Rcd::TimerCaptureCallback()
// {
//     isrLastRising = isrRising;
//     isrRising     = DL_TimerG_getCaptureCompareValue(
//                         pwmTimer, DL_TIMERG_CAPTURE_COMPARE_0_INDEX);
//     isrPwmPeriod  = isrRising - isrLastRising;

//     isrFalling = DL_TimerG_getCaptureCompareValue(
//                      pwmTimer, DL_TIMERG_CAPTURE_COMPARE_1_INDEX);

//     if (isrPwmPeriod > expectedPwmPeriod - 500 &&
//         isrPwmPeriod < expectedPwmPeriod + 500) {
//         isrPwmDutyCyclePercent =
//             ((isrFalling - isrRising) * 100.0f) / (float)isrPwmPeriod;
//         isrPwmUpdated = true;
//     }
// }

// /* =========================================================================
//  * GPIO ISR callback
//  *
//  * Called from GROUP1_IRQHandler (above) with the pin mask that fired.
//  * Each instance checks if the pin matches its own errorin pin.
//  * If matched, emergency-switch off only this connector's coil.
//  * =========================================================================*/
// void Rcd::GpioInterruptCallback(uint16_t pin)
// {
//     if (pin == rcd_dc_errorin_gpio_pinMask) {
//         isrRcdTestModeError = true;
//         if (isrRcdEnabled && isrRcdActive && powerSwitch)
//             powerSwitch->emergencySwitchOff();  /* Cuts only own coil */
//         isrRcdFired  = true;
//         isrRcdActive = false;
//     }
// }

// void Rcd::fire()
// {
//     if (isrRcdEnabled && isrRcdActive && powerSwitch) {
//         powerSwitch->emergencySwitchOff();
//         isrRcdFired  = true;
//         isrRcdActive = false;
//     }
// }

// /* =========================================================================
//  * Control helpers
//  * =========================================================================*/
// void Rcd::enable()
// {
//     DEBUG_PRINT("[RCD C%d] enable\n", connectorId);
//     // Atomic write - no critical section needed
//     isrRcdEnabled = true;
// }
// void Rcd::disable()
// {
//     DEBUG_PRINT("[RCD C%d] disable\n", connectorId);
//     // Atomic write - no critical section needed
//     isrRcdEnabled = false;
// }
// void Rcd::activate()
// {
//     DEBUG_PRINT("[RCD C%d] activate\n", connectorId);
//     // Simple boolean assignments - atomic on Cortex-M0+
//     isrRcdActive = true;
//     isrRcdTestModeError = false;
//     isrRcdFired = false;
// }
// void Rcd::deactivate()
// {
//     DEBUG_PRINT("[RCD C%d] deactivate\n", connectorId);
//     // Simple boolean assignments - atomic on Cortex-M0+
//     isrRcdActive = false;
//     isrRcdTestModeError = false;
//     isrRcdFired = false;
// }
// void Rcd::reset()
// {
//     // BUG FIX: Previously only cleared the software flag isrRcdFired.
//     // But getRcdFired() was also re-reading the raw GPIO pin every call,
//     // so if the DC_ERROR pin stayed latched HIGH after emergencySwitchOff(),
//     // getRcdFired() would immediately re-set isrRcdFired on the next call —
//     // making rcd_triggered permanently sticky and never clearable from state A.
//     // Fix: clear the GPIO interrupt latch here so the pin state is released.
//     DEBUG_PRINT("[RCD C%d] reset\n", connectorId);
//     // Simple boolean assignments - atomic on Cortex-M0+
//     isrRcdFired         = false;
//     isrRcdTestModeError = false;

//     // Clear any pending GPIO interrupt so a held-high error pin from a
//     // previous trip does not immediately re-trigger after reset().
//     DL_GPIO_clearInterruptStatus(rcd_dc_errorin_gpio_port,
//                                  rcd_dc_errorin_gpio_pinMask);
// }
// bool Rcd::getEnabled()
// {
//     // Simple boolean read - atomic on Cortex-M0+
//     return isrRcdEnabled;
// }

// /* =========================================================================
//  * getRcdFired — returns whether the RCD has fired for this connector.
//  *
//  * CRITICAL FIX: The previous implementation continuously polled the GPIO
//  * DC_ERROR pin and re-set isrRcdFired=true whenever the pin was HIGH.
//  * This caused rcd_triggered to become permanently sticky after
//  * emergencySwitchOff() because the pin stays latched HIGH, making it
//  * impossible to clear the RCD fault from state A.
//  *
//  * SOLUTION: Rely solely on isrRcdFired flag, which is:
//  *   - SET by GpioInterruptCallback() (edge-triggered ISR)
//  *   - CLEARED only by reset()
//  * The GPIO pin is NOT polled here — the ISR is the single source of truth.
//  * =========================================================================*/
// bool Rcd::getRcdFired()
// {
//     // Simple boolean read - atomic on Cortex-M0+
//     bool fired = isrRcdFired;

//     DEBUG_PRINT("[RCD C%d] getRcdFired=%d\n", connectorId, fired);
//     return fired;
// }	