#ifndef SRC_EVDRIVERS_POWERSWITCH_H_
#define SRC_EVDRIVERS_POWERSWITCH_H_

#include <stdint.h>
#include <stdio.h>
#include "Gpio.h"
#include "ti_msp_dl_config.h"

// ---------------------------------------------------------------------------
// Global (non-class) state shared across the ps_c1 (Gun1) / ps_c2 (Gun2)
// PowerSwitch instances — needed because the Merger Conductor relay is a
// single shared GPIO that depends on BOTH connectors' DC coil states
// together. Defined once in PowerSwitch.cpp.
//
//   g_dcCoilOn[1] = Gun1 DC coil energised (true) / de-energised (false)
//   g_dcCoilOn[2] = Gun2 DC coil energised (true) / de-energised (false)
//   (index 0 unused)
//
//   g_mergerOn          = last value written for the Merger pin
//                         (true = last drive was the "12V" case i.e.
//                          clearPins, false = the "0V" case i.e. setPins)
//   g_mergerInitialized  = has the Merger pin ever actually been driven yet
// ---------------------------------------------------------------------------
extern bool g_dcCoilOn[3];
extern bool g_mergerOn;
extern bool g_mergerInitialized;

class PowerSwitch {
public:
    // coilId = 1  →  Coil_L2L3  GPIOB.3  (IOMUX_PINCM16)
    //                Mirror: MIRROR_L2L3 (PB27)
    // coilId = 2  →  Coil_L1    GPIOB.4  (IOMUX_PINCM17)
    //                Mirror: MIRROR_L1   (PB0)
    PowerSwitch(Gpio    &l1mirror,
                Gpio    &l2l3mirror,
                uint8_t  coilId);

    // Legacy constructor kept for source-compatibility; timer arg is ignored.
    PowerSwitch(void    *unused,
                Gpio    &l1mirror,
                Gpio    &l2l3mirror,
                uint8_t  coilId);

    void initPWM();          // name kept; now just de-asserts the GPIO
    bool switchOnSinglePhase();
    bool switchOnThreePhase();
    bool switchOff();
    bool isOn();

    bool executeSelfTest();

    void emergencySwitchOff();
    void resetEmergencySwitchOff();

    // ------------------------------------------------------------------
    // Independent DC1/DC2 coil control.
    //
    // The AC coil (Coil_AC1/Coil_AC2) and the DC coil (Coil_DC1_1/Coil_DC2_1)
    // are physically separate relays sharing the same connector. Everest can
    // command them independently via CoilType_COIL_AC vs CoilType_COIL_DC1/2
    // in the CoilState message, so the driver must expose independent
    // control for each — switchOnSinglePhase/ThreePhase/Off below only ever
    // touch the AC coil.
    // ------------------------------------------------------------------
    void setDcCoil(bool on);   // energise/de-energise ONLY the DC coil
    bool isDcOn() const { return dcRelaisOn; }

    void setPreCoil(bool on);
    bool isPreOn() const { return preCoilOn; }
    // ------------------------------------------------------------------
    // Merger Conductor (GPIOB.23 — GPIO_GRP_0_Coil_Merger_PORT/PIN).
    //
    // This single relay is shared between BOTH connectors' DC paths, so it
    // can't live on a per-instance flag — it depends on the combined DC
    // coil state of Gun1 AND Gun2 together. See updateMergerConductor() in
    // the .cpp for the full truth table (measured in volts) and polarity
    // notes — the short version: Merger reads 12V exactly when the two DC
    // coils differ (XOR), 0V when they match.
    //
    // Re-evaluated (and unconditionally re-asserted) every time EITHER
    // connector's DC coil changes, from inside setDcCoil().
    // ------------------------------------------------------------------
    static bool isMergerConductorOn() { return g_mergerOn; }

    // Force a re-assertion of the Merger Conductor GPIO without needing a
    // DC coil change — call this periodically from the main task loop if
    // you want the pin continuously re-driven rather than only on change
    // events (protects against anything else that might touch the pin).
    static void reassertMergerConductor() { updateMergerConductor(); }

    bool relaisHealthy;

private:
    uint8_t coilId;
    bool    relaisOn;
    bool    dcRelaisOn {false};

    Gpio &l1mirror;
    Gpio &l2l3mirror;

    // Drive THIS instance's AC coil GPIO HIGH (on=true) or LOW (on=false).
    //   coilId=1  →  GPIO_GRP_0_Coil_AC1_PORT / GPIO_GRP_0_Coil_AC1_PIN
    //   coilId=2  →  GPIO_GRP_0_Coil_AC2_PORT / GPIO_GRP_0_Coil_AC2_PIN
    //
    // NOTE: this ONLY drives the AC pin now. It used to also drive the DC
    // pin for the same connector, which meant every coil command (AC or DC)
    // toggled both relays together. Use setDcCoil() to drive the DC relay.
    void setCoilGPIO(bool on);
    
    static void updateMergerConductor();

    const uint16_t relaisDelay = 100u;  // ms – mechanical settle time
    bool preCoilOn {false};
};

#endif // SRC_EVDRIVERS_POWERSWITCH_H_