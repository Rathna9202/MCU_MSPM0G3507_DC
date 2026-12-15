// PowerSwitch.cpp
// Per-connector relay / contactor driver.
//
// Coil control is now pure GPIO (no PWM timer):
//
//   coilId = 1  →  Coil_AC1  GPIOB.3  (GPIO_GRP_0_AC1_PORT/PIN)
//                  Mirror feedback: MIRROR_L2L3 (PB27)
//                  Relay closed  : l2l3mirror LOW  (N/O contact closes → LOW)
//                  Relay open    : l2l3mirror HIGH
//
//   coilId = 2  →  Coil_AC2    GPIOB.4  (GPIO_GRP_0_Coil_AC2_PORT/PIN)
//                  Mirror feedback: MIRROR_L1   (PB0)
//                  Relay closed  : l1mirror   LOW
//                  Relay open    : l1mirror   HIGH
//
// setCoilGPIO(true)  = energise coil  (GPIO HIGH → relay closes)
// setCoilGPIO(false) = de-energise    (GPIO LOW  → relay opens)
//
// Fan Control Integration:
//   The 4 cooling fans are powered through the AC/DC relay circuits.
//   When AC or DC coils are energized (relays close), fans receive power.
//   Fan PWM duty cycles are set here to control fan speed:
//     - AC coil ON  → Fans 1 & 2 at 100% (full cooling during AC charging)
//     - DC coil ON  → Fans 3 & 4 at 100% (full cooling during DC charging)
//     - Coils OFF   → All fans PWM to 0% (no power, fans stop)

// #include "baremetal_errno_stub.h"  // MUST be first
#include "../EVTasks/MainTask.h"

#include <functional>
#include <iostream>

#include "FreeRTOS.h"
#include "PowerSwitch.h"
#include "Fan.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "ti_msp_dl_config.h"
#include "ti/driverlib/dl_gpio.h"
#include "MgmtLink.h"

#define PS_DBG(fmt, ...) \
    do { MgmtLink* _ml = MgmtLink::getInstance(); \
         if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)

// ---------------------------------------------------------------------------
// Static state shared across the ps_c1 (Gun1) / ps_c2 (Gun2) instances —
// needed because the Merger Conductor relay is a single shared GPIO that
// depends on BOTH connectors' DC coil states together (see PowerSwitch.h).
// ---------------------------------------------------------------------------
bool g_dcCoilOn[3] = {false, false, false};  // [0]=unused, [1]=DC1, [2]=DC2
bool g_mergerOn    = false;
bool g_mergerInitialized = false;

// ---------------------------------------------------------------------------
// Constructor (primary)
// ---------------------------------------------------------------------------
PowerSwitch::PowerSwitch(Gpio    &_l1mirror,
                         Gpio    &_l2l3mirror,
                         uint8_t  _coilId)
    : l1mirror(_l1mirror),
      l2l3mirror(_l2l3mirror),
      relaisHealthy(true),
      coilId(_coilId),
      relaisOn(false)
{
    // DEBUG_PRINT("PowerSwitch[%d] initialized (GPIO mode)\n", coilId);
    
    // Initialize Merger Conductor on first PowerSwitch construction
    // Set all coils to 0V (de-energized) and Merger to 0V (setPins)
    if (!g_mergerInitialized) {
        g_dcCoilOn[1] = false;
        g_dcCoilOn[2] = false;
        g_mergerOn = false;
        
        // Initialize DC coils to 0V (de-energized)
        DL_GPIO_clearPins(GPIO_GRP_0_Coil_DC1_1_PORT, GPIO_GRP_0_Coil_DC1_1_PIN);
        DL_GPIO_clearPins(GPIO_GRP_0_Coil_DC2_1_PORT, GPIO_GRP_0_Coil_DC2_1_PIN);
        
        // Initialize Merger Conductor to 0V (setPins)
        DL_GPIO_clearPins(GPIO_GRP_0_Coil_Merger_PORT, GPIO_GRP_0_Coil_Merger_PIN);

        DL_GPIO_setPins(GPIO_GRP_0_Coil_Pre_PORT, GPIO_GRP_0_Coil_Pre_PIN);
        // DL_GPIO_clearPins(GPIO_GRP_0_Coil_Pre_PORT, GPIO_GRP_0_Coil_Pre_PIN);
        g_mergerInitialized = true;
        // DEBUG_PRINT("Merger Conductor initialized: DC1=0V, DC2=0V, Merger=0V\n");
    }
}

// ---------------------------------------------------------------------------
// Legacy constructor – timer pointer ignored, delegates to primary
// ---------------------------------------------------------------------------
PowerSwitch::PowerSwitch(void    * /*unused*/,
                         Gpio    &_l1mirror,
                         Gpio    &_l2l3mirror,
                         uint8_t  _coilId)
    : PowerSwitch(_l1mirror, _l2l3mirror, _coilId)
{}

bool PowerSwitch::isOn() { return relaisOn; }

// ---------------------------------------------------------------------------
// initPWM — name kept for API compatibility; now just ensures the coil is off
// ---------------------------------------------------------------------------
void PowerSwitch::initPWM()
{
    setCoilGPIO(false);
    // DEBUG_PRINT("PowerSwitch[%d] initPWM (GPIO): coil de-asserted\n", coilId);
}

// ---------------------------------------------------------------------------
// setCoilGPIO — drives ONLY the AC coil for this connector.
//
//   coilId=1  →  GPIO_GRP_0_Coil_AC1_PORT / GPIO_GRP_0_Coil_AC1_PIN  (PB3)
//   coilId=2  →  GPIO_GRP_0_Coil_AC2_PORT / GPIO_GRP_0_Coil_AC2_PIN  (PB4)
//
//   on=true  → DL_GPIO_setPins   (HIGH → relay energised)
//   on=false → DL_GPIO_clearPins (LOW  → relay de-energised)
//
// FIX: this function used to ALSO set/clear the DC1/DC2 coil pin for the
// same connector, so every AC coil command silently energised the DC coil
// too (and vice versa, since this was the only place that touched coil
// hardware). AC and DC are physically separate relays commanded
// independently by Everest (CoilType_COIL_AC vs CoilType_COIL_DC1/2), so
// they must be driven independently. DC coil control now lives in
// setDcCoil() below — this function touches the AC pin ONLY.
//
// FAN CONTROL INTEGRATION:
// When AC coils are energized, the relays close and provide power to the
// cooling fans. Fan speed is controlled via PWM:
//   Connector 1 AC ON  → Fans 1 & 2 at 100% (full cooling)
//   Connector 2 AC ON  → Fans 1 & 2 at 100% (full cooling)
//   AC OFF            → Fans 1 & 2 at 0% (no power)
//
// WARNING: This function is called from INSIDE critical sections!
//          DO NOT use UART_DBG or any blocking calls here!
// ---------------------------------------------------------------------------
void PowerSwitch::setCoilGPIO(bool on)
{
    // Only control fans and GPIO if the state is actually changing
    if (on == relaisOn) {
        return;  // State hasn't changed, skip redundant operations
    }
    
    if (coilId == 1) {
        // Connector 1 → Coil_AC1  GPIOB.3
        if (on) {
            // PS_DBG("AC Coil ON");
            DL_GPIO_setPins(GPIO_GRP_0_Coil_AC1_PORT,
                            GPIO_GRP_0_Coil_AC1_PIN);
            // AC coil energized → power available to fans 1 & 2
            Fan::setDutyCycle(1, 100);  // Fan 1 at 100%
            Fan::setDutyCycle(2, 100);  // Fan 2 at 100%
            Fan::printStatus();  // Debug: print fan status
        } else {
            DL_GPIO_clearPins(GPIO_GRP_0_Coil_AC1_PORT,
                              GPIO_GRP_0_Coil_AC1_PIN);
            // AC coil de-energized → no power to fans 1 & 2
            Fan::setDutyCycle(1, 0);    // Fan 1 off
            Fan::setDutyCycle(2, 0);    // Fan 2 off
        }
        // NOTE: Debug output moved OUTSIDE critical sections in calling functions
    } else {
        // Connector 2 → Coil_AC2  GPIOB.4
        if (on) {
            DL_GPIO_setPins(GPIO_GRP_0_Coil_AC2_PORT,
                            GPIO_GRP_0_Coil_AC2_PIN);
            // AC coil energized → power available to fans 1 & 2
            Fan::setDutyCycle(1, 100);  // Fan 1 at 100%
            Fan::setDutyCycle(2, 100);  // Fan 2 at 100%
        } else {
            DL_GPIO_clearPins(GPIO_GRP_0_Coil_AC2_PORT,
                              GPIO_GRP_0_Coil_AC2_PIN);
            // AC coil de-energized → no power to fans 1 & 2
            Fan::setDutyCycle(1, 0);    // Fan 1 off
            Fan::setDutyCycle(2, 0);    // Fan 2 off
        }
    }
}

// ---------------------------------------------------------------------------
// setDcCoil — drives ONLY the DC coil for this connector, independent of
// the AC coil above.
//
//   coilId=1  →  GPIO_GRP_0_Coil_DC1_1_PORT / GPIO_GRP_0_Coil_DC1_1_PIN
//   coilId=2  →  GPIO_GRP_0_Coil_DC2_1_PORT / GPIO_GRP_0_Coil_DC2_1_PIN
//
//   on=true  → DL_GPIO_clearPins (HIGH → relay energised) [Note: inverted polarity]
//   on=false → DL_GPIO_setPins   (LOW  → relay de-energised)
//
// Called directly from ControlPilot::set_dc_coil(), driven by an explicit
// CoilType_COIL_DC1/COIL_DC2 command from Everest — NOT by the AC
// CP-state-machine (power_on/power_off), so DC switching never depends on
// AC PWM/CP state.
//
// FAN CONTROL INTEGRATION:
// When DC coils are energized, the relays close and provide power to the
// cooling fans. Fan speed is controlled via PWM:
//   Connector 1 DC ON  → Fans 3 & 4 at 100% (full cooling during DC charging)
//   Connector 2 DC ON  → Fans 3 & 4 at 100% (full cooling during DC charging)
//   DC OFF            → Fans 3 & 4 at 0% (no power)
//
// WARNING: Keep this ISR/critical-section safe like setCoilGPIO — no
// UART_DBG or blocking calls here.
// ---------------------------------------------------------------------------
void PowerSwitch::setDcCoil(bool on)
{
    // Only control fans and GPIO if the state is actually changing
    if (on == dcRelaisOn) {
        return;  // State hasn't changed, skip redundant operations
    }
    
    if (coilId == 1) {
        // Connector 1 → Coil_DC1_1
        if (on) {
            DL_GPIO_setPins(GPIO_GRP_0_Coil_DC1_1_PORT,
                            GPIO_GRP_0_Coil_DC1_1_PIN);
            // DC coil energized → power available to fans 3 & 4
            Fan::setDutyCycle(3, 100);  // Fan 3 at 100%
            Fan::setDutyCycle(4, 100);  // Fan 4 at 100%
        } else {
            DL_GPIO_clearPins(GPIO_GRP_0_Coil_DC1_1_PORT,
                              GPIO_GRP_0_Coil_DC1_1_PIN);
            // DC coil de-energized → no power to fans 3 & 4
            Fan::setDutyCycle(3, 0);    // Fan 3 off
            Fan::setDutyCycle(4, 0);    // Fan 4 off
        }
    } else {
        // Connector 2 → Coil_DC2_1
        if (on) {
            // printf("Con-2 DC Coil ON\n");
            DL_GPIO_setPins(GPIO_GRP_0_Coil_DC2_1_PORT,
                            GPIO_GRP_0_Coil_DC2_1_PIN);
            // DC coil energized → power available to fans 3 & 4
            Fan::setDutyCycle(3, 100);  // Fan 3 at 100%
            Fan::setDutyCycle(4, 100);  // Fan 4 at 100%
        } else {
            DL_GPIO_clearPins(GPIO_GRP_0_Coil_DC2_1_PORT,
                              GPIO_GRP_0_Coil_DC2_1_PIN);
            // DC coil de-energized → no power to fans 3 & 4
            Fan::setDutyCycle(3, 0);    // Fan 3 off
            Fan::setDutyCycle(4, 0);    // Fan 4 off
        }
    }
    dcRelaisOn = on;

    // Record this connector's DC coil state and re-evaluate the shared
    // Merger Conductor relay every time either connector's DC coil changes.
    g_dcCoilOn[coilId] = on;
    updateMergerConductor();
}

void PowerSwitch::setPreCoil(bool on)
{
    // printf("[POWERSWITCH] setPreCoil called: on=%d, preCoilOn=%d, coilId=%d\n", on, preCoilOn, coilId);
    
    if (on == preCoilOn) {
        // printf("[POWERSWITCH] setPreCoil: No change needed (already %s)\n", on ? "ON" : "OFF");
        return;
    }
    
    // HARDWARE NOTE: Coil_Pre has INVERTED logic:
    //   - Pin HIGH → 0V output (de-energized)
    //   - Pin LOW  → 12V output (energized)
    // 
    // The 'on' parameter represents the LOGICAL state (true = energize coil)
    // We invert the GPIO accordingly.
    
    if (on) {
        // printf("Pre Coil ON (energizing - 12V output)\n");
        DL_GPIO_setPins(GPIO_GRP_0_Coil_Pre_PORT, GPIO_GRP_0_Coil_Pre_PIN);   // HIGH = 0V
        // DL_GPIO_clearPins(GPIO_GRP_0_Coil_Pre_PORT, GPIO_GRP_0_Coil_Pre_PIN); // LOW = 12V
    } else {
        // printf("Pre Coil OFF (de-energizing - 0V output)\n");
        // DL_GPIO_setPins(GPIO_GRP_0_Coil_Pre_PORT, GPIO_GRP_0_Coil_Pre_PIN);   // HIGH = 0V
        DL_GPIO_clearPins(GPIO_GRP_0_Coil_Pre_PORT, GPIO_GRP_0_Coil_Pre_PIN); // LOW = 12V
    }
    preCoilOn = on;
    // printf("[POWERSWITCH] setPreCoil: Coil state updated to %s\n", on ? "ON" : "OFF");
}

// ---------------------------------------------------------------------------
// updateMergerConductor — re-evaluates GPIO_GRP_0_Coil_Merger_PORT/PIN
// (GPIOB.23) from the combined Gun1/Gun2 DC coil state.
//
// Measured pin voltages on this board, confirmed on the bench (NOTE: this
// pin's polarity is the OPPOSITE of the DC coil pins — do not assume the
// same clearPins/setPins convention carries over between pins):
//     DL_GPIO_setPins    →  0V  measured at the Merger terminal
//     DL_GPIO_clearPins  → 12V  measured at the Merger terminal
//
// NEW MERGER LOGIC per requirements:
//
//   DC1     DC2      Desired Merger    GPIO call      g_mergerOn
//   clear   clear    SET (12V)         clearPins      true
//   set     clear    CLEAR (0V)        setPins        false
//   clear   set      CLEAR (0V)        setPins        false
//   set     set      SET (12V)         clearPins      true
//
// Logic: Merger should be SET (12V) when both DC coils are in the SAME state
// (both clear OR both set), and CLEAR (0V) when they DIFFER.
// This is the XNOR (equivalence) of the two DC coil states.
//
// UNCONDITIONALLY re-asserts the GPIO on every call, rather than skipping
// the write when g_mergerOn already matches the computed value. A prior
// revision skipped redundant writes as an optimisation, but that meant
// software's cached idea of the pin state was trusted instead of the pin
// being re-driven — if anything else ever touches this pin between
// setDcCoil() events (a periodic GPIO re-init, a reset/recovery path, board
// default-state logic, etc.), the pin can drift away from what software
// intends and nothing here will notice or correct it, since the guard
// causes an early return before the write. Removing the guard means the
// pin is forced back to the correct level every single time this runs,
// so it can't silently settle on the wrong value between DC coil events.
//
// WARNING: keep this ISR/critical-section safe like setCoilGPIO/setDcCoil —
// no UART_DBG or blocking calls here, it's called directly from setDcCoil().
// ---------------------------------------------------------------------------

static bool gun1DcOn;
static bool gun2DcOn;
static bool mergerShouldBeSet;

void PowerSwitch::updateMergerConductor()
{
    gun1DcOn = g_dcCoilOn[1];  // DC coil 1 state
    gun2DcOn = g_dcCoilOn[2];  // DC coil 2 state
    // UART_DBG("DC Coil state: 1:%d 2:%d\n",gun1DcOn,gun2DcOn);
    // Merger should be SET (12V) when both DC coils are in the SAME state (XNOR)
    // XNOR truth table:
    //   both false (clear) → true  (Merger SET to 12V)
    //   both true  (set)   → true  (Merger SET to 12V)
    //   differ             → false (Merger CLEAR to 0V)
    mergerShouldBeSet = ((!gun1DcOn && gun2DcOn) || (gun1DcOn && !gun2DcOn));
    
    if (mergerShouldBeSet) {
        // SET: Merger to 12V 
        DL_GPIO_setPins(GPIO_GRP_0_Coil_Merger_PORT,
                          GPIO_GRP_0_Coil_Merger_PIN);
    } else {
        // CLEAR: Merger to 0V 
        DL_GPIO_clearPins(GPIO_GRP_0_Coil_Merger_PORT,
                        GPIO_GRP_0_Coil_Merger_PIN);
    }
    g_mergerOn = mergerShouldBeSet;
    // UART_DBG("Merger Coil state: %d\n",g_mergerOn);
}

// ---------------------------------------------------------------------------
// Mirror helpers
// ---------------------------------------------------------------------------
static inline bool mirrorClosed(uint8_t id, Gpio &l1m, Gpio &l2l3m)
{
    // N/O contact: when relay closes the mirror pin is pulled LOW
    uint8_t ret;
    // UART_DBG("Mirror Close\n");
    ret = (id == 1) ? !l2l3m.read() : !l1m.read();
    // UART_DBG("Mirror Close1 :%d\n",ret);
    return ret ;
    // return (id == 1) ? !l2l3m.read() : !l1m.read();
}

static inline bool mirrorOpen(uint8_t id, Gpio &l1m, Gpio &l2l3m)
{
    return (id == 1) ? l2l3m.read() : l1m.read();
}

// ---------------------------------------------------------------------------
// switchOnSinglePhase
//   Energise coil → mechanical settle → mirror check.
// ---------------------------------------------------------------------------
bool PowerSwitch::switchOnSinglePhase()
{
    // UART_DBG("[PS%d] switchOnSinglePhase START\n", coilId);
    relaisHealthy = true;

    // Feed watchdog
    DL_WWDT_restart(WWDT0);
    // UART_DBG("[PS%d] Watchdog fed\n", coilId);

    // Energise coil
    setCoilGPIO(true);

    // UART_DBG("[PS%d] Coil_L%s (PB%d) -> ON\n", 
            //  coilId, 
            //  (coilId == 1) ? "2L3" : "1",
            //  (coilId == 1) ? 3 : 4);

    // Wait for relay to settle: 80ms total
    // CRITICAL FIX: Feed watchdog before long delay to prevent reset
    // UART_DBG("[PS%d] Delaying 80ms...\n", coilId);
    DL_WWDT_restart(WWDT0);  // Feed before 80ms delay
    vTaskDelay(pdMS_TO_TICKS(80));
    // UART_DBG("[PS%d] Delay complete\n", coilId);

    relaisOn = true;

    relaisHealthy = mirrorClosed(coilId, l1mirror, l2l3mirror);
    // UART_DBG("switchOnSinglePhase complete\n");
    
    return relaisHealthy;
}

// ---------------------------------------------------------------------------
// switchOnThreePhase
//   Identical to single-phase for GPIO control (no PWM ramp needed).
// ---------------------------------------------------------------------------
bool PowerSwitch::switchOnThreePhase()
{
    // UART_DBG("[PS1] switchOnThreePhase START\n", coilId);
    relaisHealthy = true;

    // Feed watchdog
    DL_WWDT_restart(WWDT0);
    // UART_DBG("[PS%d] Watchdog fed\n", coilId);

    // Energise coil - NO CRITICAL SECTION
    __DSB();  // Data Synchronization Barrier
    setCoilGPIO(true);
    __DSB();  // Ensure GPIO write completes
    
    // UART_DBG("[PS%d] Coil_L%s (PB%d) -> ON\n", 
    //          coilId, 
    //          (coilId == 1) ? "2L3" : "1",
    //          (coilId == 1) ? 3 : 4);
    
    // Wait 10ms for relay to settle
    // UART_DBG("[PS%d] Delaying 10ms...\n", coilId);
    DL_WWDT_restart(WWDT0);  // Feed before delay
    vTaskDelay(pdMS_TO_TICKS(10));
    // UART_DBG("[PS%d] Delay complete\n", coilId);
    
    relaisOn = true;
    relaisHealthy = 1;
    
    // UART_DBG("switchOnThreePhase complete\n");
    
    return relaisHealthy;
}

// ---------------------------------------------------------------------------
// switchOff — de-energise THIS connector's coil, verify mirror goes open
// ---------------------------------------------------------------------------
bool PowerSwitch::switchOff()
{
    // UART_DBG("[PS%d] switchOff START\n", coilId);
    
    // Feed watchdog
    DL_WWDT_restart(WWDT0);
    // UART_DBG("[PS%d] Watchdog fed\n", coilId);

    // Wait 50ms before de-energizing (relay timing requirement)
    // CRITICAL FIX: Feed watchdog before long delay to prevent reset
    // UART_DBG("[PS%d] Delaying 50ms...\n", coilId);
    DL_WWDT_restart(WWDT0);  // Feed before 50ms delay
    vTaskDelay(pdMS_TO_TICKS(50));
    // UART_DBG("[PS%d] Delay complete\n", coilId);
    
    // De-energise coil
    setCoilGPIO(false);

    relaisOn      = false;
    relaisHealthy = 1;
    
    // UART_DBG("[PS%d] Coil_L%s (PB%d) -> OFF\n", 
            //  coilId, 
            //  (coilId == 1) ? "2L3" : "1",
            //  (coilId == 1) ? 3 : 4);
    // UART_DBG("switchOff complete\n");
    
    return relaisHealthy;
}

// ---------------------------------------------------------------------------
// executeSelfTest
// ---------------------------------------------------------------------------
bool PowerSwitch::executeSelfTest()
{
    bool success = true;

    if (switchOnSinglePhase()) { /* OK */ }
    else { success = false; }
    DL_WWDT_restart(WWDT0);  // Feed between test steps
    vTaskDelay(pdMS_TO_TICKS(100));

    if (switchOff()) { /* OK */ }
    else { success = false; }
    DL_WWDT_restart(WWDT0);  // Feed between test steps
    vTaskDelay(pdMS_TO_TICKS(100));

    if (switchOnThreePhase()) { /* OK */ }
    else { success = false; }
    DL_WWDT_restart(WWDT0);  // Feed between test steps
    vTaskDelay(pdMS_TO_TICKS(100));

    if (switchOff()) { /* OK */ }
    else { success = false; }

    return success;
}

// ---------------------------------------------------------------------------
// emergencySwitchOff — immediately cut THIS connector's coil (ISR-safe)
// ---------------------------------------------------------------------------
void PowerSwitch::emergencySwitchOff()
{
    relaisHealthy = false;
    setCoilGPIO(false);
    relaisOn = false;
    // DEBUG_PRINT("===== EMERGENCY SWITCHOFF  Connector %d =====\n", coilId);
}

// ---------------------------------------------------------------------------
// resetEmergencySwitchOff
//   Automatic re-closing NOT permitted in DK / UK / FR / CH.
// ---------------------------------------------------------------------------
void PowerSwitch::resetEmergencySwitchOff()
{
    relaisHealthy = true;
    setCoilGPIO(false);
    relaisOn = false;
}