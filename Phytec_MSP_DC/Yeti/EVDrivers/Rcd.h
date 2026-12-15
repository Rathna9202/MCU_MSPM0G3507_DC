// // Rcd.h
// // Residual-Current Device driver — dual-connector support
// //
// // ┌─────────────────────────────────────────────────────────────────────────┐
// // │  CONNECTOR 1                                                             │
// // │  TEST  : PA9   GPIO_GRP_0_RCD_TEST_PORT/PIN      (IOMUX_PINCM20)        │
// // │  ERROR : PB5   GPIO_GRP_0_RCD_DC_ERROR_PORT/PIN  (IOMUX_PINCM18)        │
// // │            → edge interrupt on GPIOB_INT_IRQn                           │
// // │  PWM_IN: PB13  GPIO_RCD_PWM_IN_C0_PORT/PIN       via RCD_PWM_IN_INST    │
// // │            (TIMG12 CCP0, IOMUX_PINCM30)                                 │
// // ├─────────────────────────────────────────────────────────────────────────┤
// // │  CONNECTOR 2                                                             │
// // │  TEST  : PB9   GPIO_GRP_0_RCD2_TEST_PORT/PIN     (IOMUX_PINCM26)        │
// // │  ERROR : PB8   GPIO_GRP_0_RCD2_DC_ERROR_PORT/PIN (IOMUX_PINCM25)        │
// // │            → same GPIOB_INT_IRQn; route PB8 in IRQ handler to rcd_c2   │
// // │  PWM_IN: share RCD_PWM_IN_INST (time-multiplex) OR assign a free timer  │
// // └─────────────────────────────────────────────────────────────────────────┘
// #ifndef SRC_EVDRIVERS_RCD_H_
// #define SRC_EVDRIVERS_RCD_H_

// #include "Gpio.h"
// #include "InterruptBase.h"
// #include "PowerSwitch.h"
// #include "EVConfig.h"
// #include <stdint.h>
// #include <stdbool.h>

// class Rcd : private InterruptBase {
// public:
//     // _testout  : C1 = PA9 (GPIO_GRP_0_RCD_TEST_PORT/PIN)
//     //             C2 = PB9 (GPIO_GRP_0_RCD2_TEST_PORT/PIN)
//     // _errorin  : C1 = PB5 (GPIO_GRP_0_RCD_DC_ERROR_PORT/PIN)
//     //             C2 = PB8 (GPIO_GRP_0_RCD2_DC_ERROR_PORT/PIN)
//     // _pwmin    : C1 = PB13 via RCD_PWM_IN_INST (TIMG12 CCP0)
//     //             C2 = share RCD_PWM_IN_INST OR assign separate timer
//     // _pwmTimer : RCD_PWM_IN_INST  (TIMG12)
//     Rcd(Gpio &_testout, Gpio &_errorin, Gpio &_pwmin,
//         GPTIMER_Regs *_pwmTimer, PowerSwitch *_powerSwitch,
//         uint8_t _connectorId);

//     ~Rcd();

//     bool  executeSelfTest();
//     float getResidualCurrent();

//     void enable();
//     void disable();
//     void activate();
//     void deactivate();
//     bool getEnabled();
//     bool getRcdFired();
//     void fire();
//     void reset();

//     // ISR callbacks — call from the appropriate IRQ handler
//     void TimerCaptureCallback();
//     void TimerOverflowCallback();
//     void GpioInterruptCallback(uint16_t pin);

// private:
//     float    residualCurrentPercentPerMa;
//     uint16_t expectedPwmPeriod;

//     uint8_t      connectorId;

//     Gpio         &testout;
//     Gpio         &errorin;
//     Gpio         &pwmin;
//     GPTIMER_Regs *pwmTimer;
//     PowerSwitch  *powerSwitch;

//     /* GPIO info (used inside GpioInterruptCallback) */
//     GPIO_Regs *rcd_dc_errorin_gpio_port;
//     uint32_t   rcd_dc_errorin_gpio_pinMask;

//     /* ISR shared state */
//     volatile uint32_t isrLastRising;
//     volatile uint32_t isrRising;
//     volatile uint32_t isrFalling;

//     uint16_t isrPwmPeriod;
//     float    isrPwmDutyCyclePercent;
//     bool     isrPwmUpdated;
//     uint16_t isrPwmUpdateTimeout;
//     bool     isrRcdTestModeError;
//     bool     isrRcdEnabled;
//     bool     isrRcdActive;
//     bool     isrRcdFired;
// };

// #endif // SRC_EVDRIVERS_RCD_H_