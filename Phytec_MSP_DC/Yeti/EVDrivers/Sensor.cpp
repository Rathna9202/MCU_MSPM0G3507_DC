/*
 * Sensor.cpp - Dual-gun PT1000 (N/P taps) + MQ135 Smoke Sensor
 *
 * Implements PT1000 temperature sensing for both guns (each read via two
 * redundant ADC taps, N and P, of the same physical sense node - see
 * Sensor.h for why they're averaged rather than subtracted) and MQ135
 * smoke sensor sampling, with two-stage filtering:
 *   Stage 1: 64-sample burst average
 *   Stage 2: IIR low-pass filter (alpha = 0.1)
 *
 * Call sampleDualSensor() from task loop to sample all channels.
 * Call sendToEverest() to transmit both guns' temperature data.
 */

#include "Sensor.h"
#include "FreeRTOS.h"
#include "task.h"
#include <ti/driverlib/dl_wwdt.h>

Sensor *Sensor::instance = nullptr;

#include "MgmtLink.h"

// Helper macro to send logs via protobuf (visible on EVerest console)
#define SENSOR_LOG(fmt, ...) \
    do { \
        MgmtLink* link = MgmtLink::getInstance(); \
        if (link) { \
            link->uart_debug_send("[Sensor] " fmt, ##__VA_ARGS__); \
        } \
    } while(0)

/* ======================================================================
 * Constructor - Initialize dual-gun sensor system
 * ====================================================================== */
Sensor::Sensor(RemoteControlTX &tx1, RemoteControlTX &tx2)
    : remote_tx(tx1),
      remote_tx_c2(tx2),
      g1_avg(0),
      g1_p_avg(0),
      smoke_avg(0),
      g2_avg(0),
      g2_p_avg(0),
      iir_g1(0.0f),
      iir_g1_p(0.0f),
      iir_smoke(0.0f),
      iir_g2(0.0f),
      iir_g2_p(0.0f),
      iir_initialised(0),
      temperatureCelsius(-9999.0f),
      temperatureCelsius_G1_P(-9999.0f),
      temperatureCelsiusC2(-9999.0f),
      temperatureCelsius_G2_P(-9999.0f),
      smoke_voltage(0.0f),
      buzzer_latched(0),
      gun1_tap_fault(false),
      gun2_tap_fault(false)
{
    instance = this;
    memset((void *)g1_n_buf,  0, sizeof(g1_n_buf));
    memset((void *)smoke_buf, 0, sizeof(smoke_buf));
    memset((void *)g1_p_buf,  0, sizeof(g1_p_buf));
    memset((void *)g2_n_buf,  0, sizeof(g2_n_buf));
    memset((void *)g2_p_buf,  0, sizeof(g2_p_buf));
    // printf("init: ADC12_1 - Gun1 PT1000(N=PB18,P=PB17) + MQ135(PA15) + Gun2 PT1000(N=PA22,P=PB19)\r\n");
    // printf("PT1000 Voltage Divider: R_top=%.0f Ohm (simple divider, N/P averaged)\r\n",
    //        R_TOP_OHM);
    // printf("Smoke Threshold = %d | Samples = %d | IIR alpha = %.2f\r\n",
    //        SMOKE_THRESHOLD, SAMPLE_COUNT_DUAL, IIR_ALPHA);

    // printf("ADC12_1 ready for 5-channel sampling (Gun1 N/P, Smoke, Gun2 N/P)\r\n");
}

/* ======================================================================
 * sendToEverest()
 * EVerest linear approximation: temp_C = 92.8 - 31.0 * (raw/4095 * 3.3)
 * Simplified:                   temp_C = 92.8 - 31.0 * voltage
 * Inverted:                     voltage = (92.8 - temp_C) / 31.0
 *                               raw = voltage / 3.3 * 4095
 * ====================================================================== */
void Sensor::send_one(RemoteControlTX &tx, float temp_c, uint8_t index)
{
    /* Validate temperature is in reasonable range before sending */
    if (temp_c <= -9998.0f || temp_c > 200.0f) {
        // printf("send_one[%u]: temp out of range (%.2f), skipping\r\n", index, temp_c);
        return;
    }

    /* Calculate voltage that would produce this temperature in EVerest's linear model */
    float voltage = (92.8f - temp_c) / 31.0f;

    /* Clamp voltage to valid range [0, 3.3V] to prevent overflow */
    if (voltage < 0.0f) voltage = 0.0f;
    if (voltage > 3.3f) voltage = 3.3f;

    /* Convert voltage to raw ADC value for EVerest */
    uint16_t raw_for_everest = (uint16_t)((voltage / 3.3f) * 4095.0f);
    
    // printf("=== SENDING TO EVEREST [index %u] ===\r\n", index);
    // printf("  MCU calculated temp: %.2f C\r\n", temp_c);
    // printf("  Calculated voltage:  %.3f V\r\n", voltage);
    // printf("  Raw ADC for EVerest: %u\r\n", raw_for_everest);
    // printf("  EVerest will decode as: %.2f C (using temp = 92.8 - 31.0 * %.3f)\r\n\r\n",
        //    92.8f - 31.0f * voltage, voltage);

    /* Send temperature - function internally handles errors */
    tx.send_temperature(raw_for_everest, index);
}

void Sensor::sendToEverest()
{
    // printf("\r\n========================================\r\n");
    // printf("SENDING TEMPERATURES TO EVEREST\r\n");
    // printf("========================================\r\n");
    
    /* Gun 1: N tap = index 0, P tap = index 1 */
    // printf("Gun1_N (connector 1, index 0):\r\n");
    send_one(remote_tx, temperatureCelsius, 0);
    
    // printf("Gun1_P (connector 1, index 1):\r\n");
    send_one(remote_tx, temperatureCelsius_G1_P, 1);

    /* Gun 2: N tap = index 0, P tap = index 1 */
    // printf("Gun2_N (connector 2, index 0):\r\n");
    send_one(remote_tx_c2, temperatureCelsiusC2, 0);
    
    // printf("Gun2_P (connector 2, index 1):\r\n");
    send_one(remote_tx_c2, temperatureCelsius_G2_P, 1);

    // printf("========================================\r\n");
    // printf("EVEREST TRANSMISSION COMPLETE\r\n");
    // printf("========================================\r\n\r\n");
}

/* ======================================================================
 * PT1000 Temperature Calculation
 *
 * Circuit Analysis - Simple Voltage Divider:
 *   VCC (3.3V) -> R_top (10K) -> [ADC node] -> PT1000 -> GND
 *
 * Standard voltage divider:
 *   V_adc = VCC * R_PT1000 / (R_top + R_PT1000)
 *
 * Solving for R_PT1000:
 *   R_PT1000 = V_adc * R_top / (VCC - V_adc)
 *
 * raw_adc passed in is already the N/P-averaged, burst-averaged,
 * IIR-filtered code for one gun's PT1000 node.
 * ====================================================================== */
float Sensor::pt1000_calculate_temperature(float raw_adc, float offset_c)
{
    // printf("    pt1000_calc: raw_adc=%.2f (max=%d)\r\n", raw_adc, (int)ADC_FULL_SCALE);
    
    if (raw_adc >= ADC_FULL_SCALE) {
        // printf("    -> ERROR: raw_adc >= ADC_FULL_SCALE\r\n");
        return -999.0f;
    }
    if (raw_adc <= 0.0f) {
        // printf("    -> ERROR: raw_adc <= 0\r\n");
        return -999.0f;
    }

    /* Convert ADC reading to voltage */
    float v_adc = (raw_adc / ADC_FULL_SCALE) * ADC_VREF_V;
    float v_drop = ADC_VREF_V - v_adc;
    // printf("    v_adc=%.3fV, v_drop=%.3fV\r\n", v_adc, v_drop);

    /* Check for division by zero */
    if (v_drop < 0.001f) {
        // printf("    -> ERROR: v_drop < 0.001f (division by zero)\r\n");
        return -999.0f;
    }

    /* Calculate PT1000 resistance using simple voltage divider formula */
    float r_pt1000 = R_TOP_OHM * v_adc / v_drop;
    // printf("    r_pt1000=%.2f Ohm (valid range: 500-2000 Ohm)\r\n", r_pt1000);

    /* Sanity check: PT1000 resistance should be in reasonable range (500 to 2000 Ohm for -100C to +260C) */
    if (r_pt1000 < 500.0f || r_pt1000 > 2000.0f) {
        // printf("    -> ERROR: PT1000 resistance out of range\r\n");
        return -999.0f;
    }

    /* Calculate temperature using PT1000 linear approximation */
    float temperature = (r_pt1000 - PT1000_R0) / (PT1000_R0 * PT1000_ALPHA);
    // printf("    temp_before_cal=%.2f C\r\n", temperature);

    /* Apply calibration offset to match actual temperature */
    temperature += offset_c;
    // printf("    temp_after_cal=%.2f C (offset=%.1f C)\r\n", temperature, offset_c);

    return temperature;
}

/* ======================================================================
 * Smoke Sensor Voltage Calculation
 * ====================================================================== */
float Sensor::smoke_calculate_voltage(float raw_adc)
{
    return (raw_adc / ADC_FULL_SCALE) * ADC_VREF_V;
}

/* ======================================================================
 * sampleDualSensor() - 5-channel sampling (Gun1 N/P, Smoke, Gun2 N/P)
 * with IIR filtering
 * ====================================================================== */
void Sensor::sampleDualSensor()
{
    // printf("sampleDualSensor\n");

    uint8_t successful_samples = 0;  /* Track how many samples succeeded */

    /* All 5 ADC memory results must be loaded before we read any of them -
     * checking the AND of all five flags is robust regardless of which
     * physical order SysConfig assigned the channels to MEM0..MEM4. */
    const uint32_t kRequiredFlags =
            DL_ADC12_INTERRUPT_MEM0_RESULT_LOADED |
            DL_ADC12_INTERRUPT_MEM1_RESULT_LOADED |
            DL_ADC12_INTERRUPT_MEM2_RESULT_LOADED |
            DL_ADC12_INTERRUPT_MEM3_RESULT_LOADED |
            DL_ADC12_INTERRUPT_MEM4_RESULT_LOADED;

    /* ==============================================================
     * PHASE 1: Collect SAMPLE_COUNT_DUAL raw ADC samples
     * ============================================================== */
    for (uint8_t i = 0; i < SAMPLE_COUNT_DUAL; i++)
    {
        /* Yield to other tasks every 8 samples to prevent starvation */
        if (i > 0 && i % 8 == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }

        DL_ADC12_startConversion(ADC12_1_INST);

        /* Wait for ALL 5 channels in the sequence to complete.
         * Even without interrupts enabled, the raw interrupt status flags
         * are still set by hardware when each conversion completes. */
        uint32_t timeout = 100000;  /* Timeout counter to prevent infinite loop */
        while ((DL_ADC12_getRawInterruptStatus(ADC12_1_INST, kRequiredFlags)
                & kRequiredFlags) != kRequiredFlags) {
            /* Feed watchdog every 10000 iterations to prevent system reset during ADC wait */
            if (timeout % 10000 == 0) {
                DL_WWDT_restart(WWDT0);
            }
            if (--timeout == 0) {
                // printf("ADC timeout on sample %d\n", i);
                break;
            }
        }

        if (timeout == 0) {
            DL_ADC12_stopConversion(ADC12_1_INST);
            /* Use zero for failed samples - won't significantly affect average */
            g1_n_buf[i]  = 0;
            smoke_buf[i] = 0;
            g1_p_buf[i]  = 0;
            g2_n_buf[i]  = 0;
            g2_p_buf[i]  = 0;
            continue;  /* Skip to next sample */
        }

        /* Clear the raw status flags */
        DL_ADC12_clearInterruptStatus(ADC12_1_INST, kRequiredFlags);

        /* Read all five memory channels after sequence completes */
        g1_n_buf[i]  = DL_ADC12_getMemResult(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C1_N);
        smoke_buf[i] = DL_ADC12_getMemResult(ADC12_1_INST, ADC12_1_ADCMEM_Smoke_Sensor);
        g1_p_buf[i]  = DL_ADC12_getMemResult(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C1_P);
        g2_n_buf[i]  = DL_ADC12_getMemResult(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C2_N);
        g2_p_buf[i]  = DL_ADC12_getMemResult(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C2_P);

        successful_samples++;

        DL_ADC12_stopConversion(ADC12_1_INST);
        /* Small delay between reads (~1ms at 32MHz) */
        for (volatile uint32_t d = 0; d < 6400; d++);
    }

    /* If we got zero successful samples, return early with invalid data */
    if (successful_samples == 0) {
        temperatureCelsius   = -9999.0f;
        temperatureCelsiusC2 = -9999.0f;
        smoke_voltage        = 0.0f;
        buzzer_latched       = 0;
        return;
    }

    // printf("ADC samples: %d/%d successful\n", successful_samples, SAMPLE_COUNT_DUAL);

    /* ==============================================================
     * PHASE 2: 64-sample burst average
     *
     * NOTE: using the _N tap alone per gun (PB18 for Gun1, PA22 for
     * Gun2) - the _P pad (PB17 / PB19) is currently unpopulated on this
     * board, so it is sampled (sequence requires it) but intentionally
     * NOT included in the average. Once _P is physically wired for a
     * given gun, change the corresponding sum below back to
     * (g{1,2}_n_buf[i] + g{1,2}_p_buf[i]) / 2.
     * ============================================================== */
    uint32_t g1_sum = 0, g1_p_sum = 0, smoke_sum = 0, g2_sum = 0, g2_p_sum = 0;

    for (uint8_t i = 0; i < SAMPLE_COUNT_DUAL; i++)
    {
        g1_sum    += g1_n_buf[i];   /* Gun1: _N only (PB18) */
        g1_p_sum  += g1_p_buf[i];   /* Gun1 P tap (PB17) */
        g2_sum    += g2_n_buf[i];   /* Gun2: _N only (PA22) */
        g2_p_sum  += g2_p_buf[i];   /* Gun2 P tap (PB19) */
        smoke_sum += smoke_buf[i];

        for (volatile uint32_t d = 0; d < 6400; d++);
    }
    
    g1_avg    = g1_sum    / SAMPLE_COUNT_DUAL;
    g2_avg    = g2_sum    / SAMPLE_COUNT_DUAL;
    smoke_avg = smoke_sum / SAMPLE_COUNT_DUAL;
    g1_p_avg  = g1_p_sum  / SAMPLE_COUNT_DUAL;
    g2_p_avg  = g2_p_sum  / SAMPLE_COUNT_DUAL;

    /* _P pad unpopulated for now -> mismatch check is meaningless, always false */
    gun1_tap_fault = false;
    gun2_tap_fault = false;

    /* ==============================================================
     * PHASE 3: IIR Low-Pass Filter
     * ============================================================== */
    if (!iir_initialised)
    {
        iir_g1          = (float)g1_avg;
        iir_g1_p        = (float)g1_p_avg;
        iir_g2          = (float)g2_avg;
        iir_g2_p        = (float)g2_p_avg;
        iir_smoke       = (float)smoke_avg;
        iir_initialised = 1;
    }
    else
    {
        iir_g1 = (1.0f - IIR_ALPHA) * iir_g1 + IIR_ALPHA * (float)g1_avg;
        iir_g1_p = (1.0f - IIR_ALPHA) * iir_g1_p + IIR_ALPHA * (float)g1_p_avg;
        iir_g2 = (1.0f - IIR_ALPHA) * iir_g2 + IIR_ALPHA * (float)g2_avg;
        iir_g2_p = (1.0f - IIR_ALPHA) * iir_g2_p + IIR_ALPHA * (float)g2_p_avg;
        iir_smoke = (1.0f - IIR_ALPHA) * iir_smoke + IIR_ALPHA * (float)smoke_avg;
    }
    temperatureCelsius   = pt1000_calculate_temperature(iir_g1, PT1000_TEMP_OFFSET_G1);
    temperatureCelsius_G1_P = pt1000_calculate_temperature(iir_g1_p, PT1000_TEMP_OFFSET_G1);
    // printf("  -> Gun1 Temperature: %.2f C\r\n", temperatureCelsius);
    
    temperatureCelsiusC2 = pt1000_calculate_temperature(iir_g2, PT1000_TEMP_OFFSET_G2);
    temperatureCelsius_G2_P = pt1000_calculate_temperature(iir_g2_p, PT1000_TEMP_OFFSET_G2);
    // printf("  -> Gun2 Temperature: %.2f C\r\n\r\n", temperatureCelsiusC2);

    // printf("  Gun1 filtered ADC: %.2f | Gun2 filtered ADC: %.2f\r\n", iir_g1, iir_g2);

    /* ==============================================================
     * PHASE 4B: Smoke -> Voltage
     * ============================================================== */
    smoke_voltage = smoke_calculate_voltage(iir_smoke);

    /* ==============================================================
     * PHASE 4C: Smoke detection
     * ============================================================== */
    buzzer_latched = (iir_smoke > (float)SMOKE_THRESHOLD) ? 1U : 0U;

    /* ==============================================================
     * PHASE 5: Print results
     * ============================================================== */
    // printf("--- PT1000 Gun1 (PB18/PB17) ---\r\n");
    if (temperatureCelsius <= -998.0f) {
        // printf("  Temperature : ERROR (open/short circuit)\r\n");
        // printf("  Raw ADC     : %.0f (expected 200-3000 for normal range)\r\n", iir_g1);
        if (iir_g1 > 3500) {
            // printf("  DIAGNOSIS   : OPEN CIRCUIT (sensor disconnected or broken wire)\r\n");
        } else if (iir_g1 < 100) {
            // printf("  DIAGNOSIS   : SHORT CIRCUIT (sensor shorted to ground)\r\n");
        }
    } else {
        int16_t t_int  = (int16_t)temperatureCelsius;
        int16_t t_frac = (int16_t)((temperatureCelsius - (float)t_int) * 100.0f);
        if (t_frac < 0) t_frac = -t_frac;
        // printf("  Temperature : %d.%02d C\r\n", t_int, t_frac);
        // printf("  Raw ADC     : %.0f\r\n", iir_g1);
    }

    // printf("--- PT1000 Gun2 (PA22/PB19) ---\r\n");
    if (temperatureCelsiusC2 <= -998.0f) {
        // printf("  Temperature : ERROR (open/short circuit)\r\n");
        // printf("  Raw ADC     : %.0f (expected 200-3000 for normal range)\r\n", iir_g2);
        if (iir_g2 > 3500) {
            // printf("  DIAGNOSIS   : OPEN CIRCUIT (sensor disconnected or broken wire)\r\n");
            // printf("  ACTION      : Check connector X29 (Gun2 PT1000) wiring\r\n");
        } else if (iir_g2 < 100) {
            // printf("  DIAGNOSIS   : SHORT CIRCUIT (sensor shorted to ground)\r\n");
        }
    } else {
        int16_t t2_int  = (int16_t)temperatureCelsiusC2;
        int16_t t2_frac = (int16_t)((temperatureCelsiusC2 - (float)t2_int) * 100.0f);
        if (t2_frac < 0) t2_frac = -t2_frac;
        // printf("  Temperature : %d.%02d C\r\n", t2_int, t2_frac);
        // printf("  Raw ADC     : %.0f\r\n", iir_g2);
    }

    // printf("--- Smoke Sensor (PA15) ---\r\n");
    {
        int16_t v_int  = (int16_t)smoke_voltage;
        int16_t v_frac = (int16_t)((smoke_voltage - (float)v_int) * 1000.0f);
        // printf("  Voltage     : %d.%03d V\r\n", v_int, v_frac);
    }

    // printf("  Status      : %s\r\n\r\n",
    //        buzzer_latched ? "*** SMOKE DETECTED ***" : "CLEAR");
}