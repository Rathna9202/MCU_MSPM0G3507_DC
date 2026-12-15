#ifndef ADC_MSPM0_DRIVER_H
#define ADC_MSPM0_DRIVER_H

#include <stdint.h>
#include <ti_msp_dl_config.h>

#define ADC_SAMPLE_SIZE      (50)

// =============================================================================
// CRITICAL: ADC_FIFO_SAMPLES MUST be a multiple of 3.
//
// The ADC0 runs a 3-slot AUTO_NEXT sequence: [C1, C2, PP, C1, C2, PP, ...]
// If FIFO_SAMPLES is not divisible by 3 the DMA burst ends mid-sequence,
// so the NEXT burst starts at a different channel (phase drift).
//
// With FIFO_SAMPLES=50 (old value, NOT divisible by 3):
//   Burst 0 starts at C1  (50 % 3 = 2 → next starts at PP)
//   Burst 1 starts at PP  (100 % 3 = 1 → next starts at C2)
//   Burst 2 starts at C2  (150 % 3 = 0 → next starts at C1)
//   Burst 3 starts at C1  ... and it repeats with period 3
// This produces the stride-3 corruption seen in the cpHiArr rolling buffer.
//
// Fix: 24 = 8 × 3 → exactly 8 complete [C1,C2,PP] cycles per DMA burst.
// Every burst starts aligned at C1 regardless of timing.
// NOTE: SysConfig ADC12 sampCnt max = 24, so ADC_FIFO_SAMPLES must equal 24.
// =============================================================================
#define ADC_FIFO_SAMPLES     (32)    // MUST equal SysConfig sampCnt (max 24) and be divisible by 3

#define ADC_REF_VOLTAGE      3.3f
#define ADC_MAX_COUNTS       4095.0f

#define ADC1_SAMPLE_SIZE    (64)
// #define ADC1_FIFO_SAMPLES   (ADC1_SAMPLE_SIZE / 2)   // 32 — FIFO packs 2 per word

// -------------------------------------------------------
// Connector channel selector for CP ADC reads
// -------------------------------------------------------
enum class CpChannel {
    C0 = 0,  // Connector 1: PA27 -> MEM_IDX_0
    C1 = 1   // Connector 2: PA26 -> MEM_IDX_2
};

class Adc {
public:
    Adc();

    static Adc* instance;

    static constexpr uint8_t AVG = 8;
    
    float cpAdcToWireVoltage(float adc_voltage);

    float getEvsePP();
    float getSupply12V();
    float getSupplyN12V();
    float getTemperature();
    
    /* CP interface — Connector 1 (C0, PA27) */
    void triggerEvseCPHi();
    void triggerEvseCPLo();
    void getEvseCPHi(float *out);
    void getEvseCPLo(float *out);

    /* CP interface — Connector 2 (C1, PA26) */
    void triggerEvseCPHi_C1();
    void triggerEvseCPLo_C1();
    void getEvseCPHi_C1(float *out);
    void getEvseCPLo_C1(float *out);

    /* PP interface — Proximity Pilot for both connectors */
    float getPP_C1();  // Connector 1 PP (MEM_IDX_2, PA25)
    float getPP_C2();  // Connector 2 PP (MEM_IDX_3, PA24)

    /* Processing — pass channel so the ISR knows which buffer to fill */
    void processSamples(CpChannel ch = CpChannel::C0);

    /* DMA flags */
    volatile bool adc0Done;

    /* DMA buffers */
    volatile uint16_t adc0Samples[ADC_FIFO_SAMPLES];

    /* PT100 interface */
    void  samplePT100();
    float getPT100Temperature();
    
private:
    /* Helper: reconfigure ADC0 MEM_IDX_0 for channel selection */
    void _selectAdcChannel(CpChannel ch);

    /* CP storage — Connector 1 (C0) */
    uint16_t evseCPHi[AVG];
    uint16_t evseCPLo[AVG];
    volatile uint8_t evseCPHiIdx;
    volatile uint8_t evseCPLoIdx;

    /* CP storage — Connector 2 (C1) */
    uint16_t evseCPHi_C1[AVG];
    uint16_t evseCPLo_C1[AVG];
    volatile uint8_t evseCPHiIdx_C1;
    volatile uint8_t evseCPLoIdx_C1;

    // evseCPSampleTarget:
    //   0 = none
    //   1 = Lo  C0
    //   2 = Hi  C0
    //   3 = Lo  C1
    //   4 = Hi  C1
    volatile uint8_t evseCPSampleTarget;

    volatile uint16_t evsePP, supply12V;
    volatile uint16_t supplyN12V, temperature;
    
    /* PP (Proximity Pilot) storage — running average */
    volatile uint16_t pp_C1_raw;  // Connector 1 PP (MEM_IDX_2)
    volatile uint16_t pp_C2_raw;  // Connector 2 PP (MEM_IDX_3)
};

#endif