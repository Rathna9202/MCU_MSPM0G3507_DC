#ifndef PT1000_H
#define PT1000_H

/*
 * Sensor.h — Dual-gun PT1000 (N/P redundant taps each) + MQ135 Smoke Sensor
 *
 * Hardware (from ti_msp_dl_config.h, ADC12_1_INST = ADC1, 5-slot SEQUENCE):
 *   MEM0 -> ADC12_1_ADCMEM_PT1000_C1_N   - Gun1 PT1000 node, tap 1 (MSP_P1_PTC-1)
 *   MEM1 -> ADC12_1_ADCMEM_Smoke_Sensor  - MQ135 (PA15)
 *   MEM2 -> ADC12_1_ADCMEM_PT1000_C1_P   - Gun1 PT1000 node, tap 2 (MSP_P1_PTC-2)
 *   MEM3 -> ADC12_1_ADCMEM_PT1000_C2_N   - Gun2 PT1000 node, tap 1 (MSP_P2_PTC-1)
 *   MEM4 -> ADC12_1_ADCMEM_PT1000_C2_P   - Gun2 PT1000 node, tap 2 (MSP_P2_PTC-2)
 *
 * Circuit (per schematic "EV1: Pt1000 at DC Contacts" / "EV2: Pt1000 at DC Contacts"):
 *   VCC_3V3_S -> R410 (10K) -+
 *                            +-> single shared node -> connector (X19/X29) -> off-board PT1000 -> GND
 *   VCC_3V3_S -> R471 (10K) -+
 *   Only ONE of R410/R471 is populated per board ("Single 10K fitted").
 *   MSP_P{1,2}_PTC-1 (=_N) and MSP_P{1,2}_PTC-2 (=_P) both tap THE SAME
 *   electrical node - there is no resistor between them, so this is NOT a
 *   differential/Kelvin pair. _N and _P are two redundant ADC pins reading
 *   the identical PT1000 sense voltage.
 *   => Correct handling: average N and P raw ADC codes together, then run
 *      the result through the normal single-node divider formula
 *      (R_pullup = 10k, VREF = VDDA = 3.3V) - same formula used before this
 *      dual-tap layout existed. Averaging also gives a cheap fault check:
 *      if N and P disagree by a lot, one ADC pin/pad is probably damaged.
 *
 * Two-Stage Filtering (applied per gun, after N/P averaging):
 *   Stage 1: 64-sample burst average -> kills high-freq ADC noise
 *   Stage 2: IIR across reading cycles -> kills inter-reading jitter
 */

#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "RemoteControlTX.h"

/* --- PT1000 Constants ------------------------------------------- */
#define PT1000_R0               1000.0f   /* PT1000 resistance at 0C (Ohm)         */
#define PT1000_ALPHA            0.003851f /* IEC 60751 temperature coefficient /C  */
#define R_TOP_OHM               10000.0f  /* Single 10K fitted (R410 or R471 only) */
#define ADC_VREF_V              3.3f      /* VDDA reference voltage                */
#define ADC_FULL_SCALE          4095.0f   /* 12-bit ADC max count                  */

/* --- PT1000 Calibration ------------------------------------------ */
#define PT1000_TEMP_OFFSET_G1      -8.0f
#define PT1000_TEMP_OFFSET_G2      -8.0f      /* Temperature offset correction (C)     */
                                          /* Adjusted to match room temperature    */
                                          /* Raw calc: ~41°C → After offset: ~33°C */

/* --- N/P tap agreement check ------------------------------------- */
#define PT1000_NP_MAX_DELTA_RAW 100       /* Max allowed |N-P| raw counts before
                                            * flagging a tap-mismatch fault      */

/* --- Smoke Sensor Constants --------------------------------------- */
#define SMOKE_THRESHOLD         300       /* Raw ADC threshold for smoke alarm      */
#define SAMPLE_COUNT_DUAL       64        /* Number of fast samples to average      */

/* --- IIR Filter Constants ------------------------------------------ */
#define IIR_ALPHA               0.1f      /* Filter coefficient (0.0-1.0)          */

class Sensor {
public:
    /* tx1 tags outgoing messages with connector=1 (Gun1), tx2 with connector=2 (Gun2) */
    Sensor(RemoteControlTX &tx1, RemoteControlTX &tx2);

    /* Samples all 5 ADC channels (Gun1 N/P, Smoke, Gun2 N/P) with IIR filtering */
    void sampleDualSensor();

    /* Send both guns' temperatures to EVerest (one message per connector) */
    void sendToEverest();

    float getTemperature()   const { return temperatureCelsius; }    /* Gun1 */
    float getTemperatureC2() const { return temperatureCelsiusC2; }  /* Gun2 */
    float getSmokeVoltage()  const { return smoke_voltage; }
    bool  isSmokeDetected()  const { return buzzer_latched; }
    bool  isGun1TapFault()   const { return gun1_tap_fault; }
    bool  isGun2TapFault()   const { return gun2_tap_fault; }

    static Sensor *instance;

private:
    RemoteControlTX &remote_tx;     /* Gun 1 */
    RemoteControlTX &remote_tx_c2;  /* Gun 2 */

    // float    temperatureCelsius;    /* Gun1 PT1000 */
    // float    temperatureCelsiusC2;  /* Gun2 PT1000 */

    /* --- Raw sample buffers (one per ADC memory slot) --------------- */
    uint32_t g1_n_buf[SAMPLE_COUNT_DUAL];   /* MEM0 - Gun1 tap N */
    uint32_t smoke_buf[SAMPLE_COUNT_DUAL];  /* MEM1 - Smoke      */
    uint32_t g1_p_buf[SAMPLE_COUNT_DUAL];   /* MEM2 - Gun1 tap P */
    uint32_t g2_n_buf[SAMPLE_COUNT_DUAL];   /* MEM3 - Gun2 tap N */
    uint32_t g2_p_buf[SAMPLE_COUNT_DUAL];   /* MEM4 - Gun2 tap P */

    // uint32_t g1_avg;      /* Gun1 (N+P)/2, 64-sample averaged raw counts */
    // uint32_t smoke_avg;
    // uint32_t g2_avg;      /* Gun2 (N+P)/2, 64-sample averaged raw counts */

    // float    iir_g1;      /* IIR state: filtered Gun1 raw   */
    // float    iir_smoke;   /* IIR state: filtered Smoke raw  */
    // float    iir_g2;      /* IIR state: filtered Gun2 raw   */
    uint8_t  iir_initialised;

    uint32_t g1_avg, g1_p_avg, smoke_avg, g2_avg, g2_p_avg;
    float iir_g1, iir_g1_p, iir_smoke, iir_g2, iir_g2_p;
    float temperatureCelsius, temperatureCelsius_G1_P;
    float temperatureCelsiusC2, temperatureCelsius_G2_P;

    float    smoke_voltage;
    uint8_t  buzzer_latched;

    bool     gun1_tap_fault;  /* set if N/P disagreed beyond PT1000_NP_MAX_DELTA_RAW */
    bool     gun2_tap_fault;

    /* --- Helper functions --------------------------------------------- */
    float pt1000_calculate_temperature(float raw_adc, float offset_c);
    float    smoke_calculate_voltage(float raw_adc);
    void     send_one(RemoteControlTX &tx, float temp_c, uint8_t index);
};

#endif /* PT1000_H */