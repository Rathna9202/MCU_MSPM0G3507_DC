#ifndef SRC_EVDRIVERS_FAN_H_
#define SRC_EVDRIVERS_FAN_H_

#include <stdint.h>
#include "ti_msp_dl_config.h"

// ---------------------------------------------------------------------------
// Fan Control Class
//
// Controls 4 fans using PWM only. The fans are powered through the AC/DC
// relay circuits controlled by PowerSwitch, so they will only operate when
// the respective AC or DC coils are energized.
//
//   - FAN_1_2_PWM (TIMG6): Channel 0 (PB2) = Fan 1, Channel 1 (PB11) = Fan 2
//   - FAN_3_4_PWM (TIMG7): Channel 0 (PA28) = Fan 3, Channel 1 (PA4) = Fan 4
//
// The fans are physically powered through the relay-controlled power path,
// so PowerSwitch AC/DC coils must be energized for fans to actually run.
// This class only controls the PWM duty cycle (fan speed).
//
// Usage:
//   Fan::init();                    // Initialize PWM timers
//   Fan::setDutyCycle(1, 50);       // Set Fan 1 to 50% duty cycle
//   Fan::setDutyCycle(2, 75);       // Set Fan 2 to 75% duty cycle
//   Fan::setDutyCycle(3, 25);       // Set Fan 3 to 25% duty cycle
//   Fan::setDutyCycle(4, 100);      // Set Fan 4 to 100% duty cycle
//   Fan::allOff();                  // Set all fans to 0% duty cycle
//
// Note: Fans will only actually spin when PowerSwitch AC/DC coils are ON.
// ---------------------------------------------------------------------------

class Fan {
public:
    // Initialize PWM timers
    static void init();
    
    // Set PWM duty cycle for a specific fan (1-4)
    // fanId: 1-4
    // dutyCycle: 0-100 (percentage)
    // Returns: true on success, false if fanId invalid
    //
    // Note: Fan will only physically spin if PowerSwitch AC/DC coils are energized
    static bool setDutyCycle(uint8_t fanId, uint8_t dutyCycle);
    
    // Get current duty cycle for a specific fan (1-4)
    // Returns: 0-100 (percentage), or 0 if fanId invalid
    static uint8_t getDutyCycle(uint8_t fanId);
    
    // Turn off all fans (sets all PWM to 0%)
    static void allOff();
    
    // Start PWM timers (called after init or after stopping)
    static void startPWM();
    
    // Stop PWM timers
    static void stopPWM();
    
    // Diagnostic: Print current PWM timer status
    static void printStatus();

private:
    static uint8_t s_dutyCycle[5];  // [0]=unused, [1-4]=fan duty cycles
    
    // PWM period for both timers (controls PWM frequency)
    // Default 1000 gives ~32kHz PWM frequency (32MHz / 1000)
    static const uint32_t PWM_PERIOD = 1000;
    
    // Convert duty cycle percentage (0-100) to timer compare value
    static uint32_t dutyCycleToCompareValue(uint8_t dutyCycle);
};

#endif // SRC_EVDRIVERS_FAN_H_
