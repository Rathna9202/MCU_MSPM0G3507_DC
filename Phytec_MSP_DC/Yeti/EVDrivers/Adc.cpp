// Adc.cpp — fixed version

#include "../EVTasks/MainTask.h"
// #include "baremetal_errno_stub.h"

#include "Adc.h"
#include <stdio.h>
#include <string.h>

#include <ti/driverlib/dl_dma.h>
#include <ti/driverlib/dl_adc12.h>
#include "ti_msp_dl_config.h"

Adc adc;
Adc* Adc::instance = nullptr;

#include "MgmtLink.h"

#define ADC_DBG(fmt, ...) \
    do { MgmtLink* _ml = MgmtLink::getInstance(); \
         if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)

static void _captureAndAverage(volatile uint16_t *samples,
                                volatile bool     *doneFlag,
                                uint16_t          *out_avgC1,
                                uint16_t          *out_avgC2,
                                uint16_t          *out_avgC1state)
{
    *doneFlag = false;

    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)samples);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, ADC_FIFO_SAMPLES);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

    DL_ADC12_startConversion(ADC12_0_INST);

    // CRITICAL FIX: __WFI can block indefinitely if interrupt never fires
    // Add timeout to prevent infinite blocking
    while (!(*doneFlag)) {
        uint32_t timeout = 100000;
        while (!(*doneFlag) && timeout > 0) {
            __WFI();
            timeout--;
        }
        if (timeout == 0) {
            DEBUG_PRINT("[ADC] Timeout waiting for DMA done flag\n");
            return;  // Exit on timeout to prevent infinite block
        }
        break;  // Exit loop when done flag is set
    }

    uint32_t sumC1 = 0, sumC2 = 0, sumC1state = 0;
    uint32_t countC1 = 0, countC2 = 0, countC1state = 0;

    for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i++) {
        uint16_t raw  = samples[i] & 0x0FFF;
        uint32_t slot = i % 3;
        if      (slot == 0) { sumC1      += raw; countC1++;      }  // PA27 — C1 sense
        else if (slot == 1) { sumC2      += raw; countC2++;      }  // PA26 — C2
        else                { sumC1state += raw; countC1state++; }  // PA25 — C1 state
    }

    *out_avgC1      = (countC1      > 0) ? (uint16_t)(sumC1      / countC1)      : 0u;
    *out_avgC2      = (countC2      > 0) ? (uint16_t)(sumC2      / countC2)      : 0u;
    *out_avgC1state = (countC1state > 0) ? (uint16_t)(sumC1state / countC1state) : 0u;
}

// =============================================================================
// Constructor
// =============================================================================
Adc::Adc()
{
    DEBUG_PRINT("ADC Constructor Called...\n");
    instance = this;

    adc0Done = false;
    evseCPHiIdx    = evseCPLoIdx    = 0;
    evseCPHiIdx_C1 = evseCPLoIdx_C1 = 0;
    evseCPSampleTarget = 0;

    evsePP     = 0;
    supply12V  = 0;
    supplyN12V = 0;
    temperature = 0;
    
    pp_C1_raw = 0;
    pp_C2_raw = 0;

    DL_GPIO_initPeripheralAnalogFunction(GPIO_ADC12_0_IOMUX_C0);  // PA27 — C1
    DL_GPIO_initPeripheralAnalogFunction(IOMUX_PINCM59);          // PA26 — C2

    SYSCFG_DL_init();

    /* ADC0 DMA — burst ADC_FIFO_SAMPLES words per trigger */
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID,
        (uint32_t)DL_ADC12_getFIFOAddress(ADC12_0_INST));
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID,
        (uint32_t)&adc0Samples[0]);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, ADC_FIFO_SAMPLES);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);
    DL_ADC12_enableConversions(ADC12_0_INST);

    DL_TimerG_startCounter(TIMER_0_INST);

    // -------------------------------------------------------------------------
    // Pre-fill: Do NOT pre-fill with hardware reads here.
    // The CP enable GPIO is not yet active (ControlPilot_HAL hasn't been
    // constructed), so readings would be garbage (~60 raw → −16V).
    // Instead, zero-fill and let the first few readCPSignal() calls populate
    // real data.  The state machine already has a "hold last known state"
    // mechanism for invalid readings, so this is safe.
    // -------------------------------------------------------------------------
    memset((void*)evseCPLo,    0, sizeof(evseCPLo));
    memset((void*)evseCPHi,    0, sizeof(evseCPHi));
    memset((void*)evseCPLo_C1, 0, sizeof(evseCPLo_C1));
    memset((void*)evseCPHi_C1, 0, sizeof(evseCPHi_C1));

    DEBUG_PRINT("[ADC] Buffers zeroed — will fill from live samples.\n");
}

// =============================================================================
// Trigger functions
// =============================================================================

void Adc::triggerEvseCPLo()    { evseCPSampleTarget = 1; }
void Adc::triggerEvseCPHi()    { evseCPSampleTarget = 2; }
void Adc::triggerEvseCPLo_C1() { evseCPSampleTarget = 3; }
void Adc::triggerEvseCPHi_C1() { evseCPSampleTarget = 4; }

// =============================================================================
// processSamples — capture one DMA burst, de-interleave with stride 3,
// store averaged values into the appropriate rolling buffers.
//
// KEY FIX: Now writes ALL AVG slots in one call so there is no stale data.
//
// Slot mapping:
//   slot 0 (index%3==0) → CP2 state  (PA26, MEM_IDX_0)
//   slot 1 (index%3==1) → PP1 state  (PA25, MEM_IDX_1)
//   slot 2 (index%3==2) → PP2 state  (PA24, MEM_IDX_2)
//   slot 3 (index%3==3) → CP1 state  (PA27, MEM_IDX_3)
// ============================================================================

void Adc::processSamples(CpChannel /*ch — unused*/)
{
    uint16_t avgC1, avgC2, avgC1state;
    _captureAndAverage(adc0Samples, &adc0Done, &avgC1, &avgC2, &avgC1state);

    // Debug: Print all samples to verify pattern
    // printf("ADC Sample Debug (stride-4 pattern):\n");
    for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i++) {
        uint16_t raw = adc0Samples[i] & 0x0FFF;
        float voltage = ((float)raw / 4095.0f) * 3.3f;
        const char* label = "";
        if (i % 4 == 0) label = " <- CP2";
        else if (i % 4 == 1) label = " <- PP1";
        else if (i % 4 == 2) label = " <- PP2";
        else label = " <- CP1";
        // printf("  adc0Samples[%2u] = %4u (0x%03X) = %.3fV%s\n", 
        //             i, raw, raw, voltage, label);
    }
    // for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i++) {}
    uint32_t sum_pp1 = 0, count_pp1 = 0;
    uint32_t sum_pp2 = 0, count_pp2 = 0;
    
    for (uint32_t i = 1; i < ADC_FIFO_SAMPLES; i+=4) {
        uint16_t raw = adc0Samples[i] & 0x0FFF;
        // PP1 - Connector 1
        sum_pp1 += raw;
        count_pp1++;
    }

    for (uint32_t i = 2; i < ADC_FIFO_SAMPLES; i+=4) {
        uint16_t raw = adc0Samples[i] & 0x0FFF;
        // PP2 - Connector 2
        sum_pp2 += raw;
        count_pp2++;
    }
    // Update running averages
    if (count_pp1 > 0) pp_C1_raw = (uint16_t)(sum_pp1 / count_pp1);
    if (count_pp2 > 0) pp_C2_raw = (uint16_t)(sum_pp2 / count_pp2);
    
    // printf("PP1: sum=%lu, count=%lu, avg_raw=%u, voltage=%.3fV\n", 
    //        (unsigned long)sum_pp1, (unsigned long)count_pp1, pp_C1_raw, getPP_C1());
    // printf("PP2: sum=%lu, count=%lu, avg_raw=%u, voltage=%.3fV\n", 
    //        (unsigned long)sum_pp2, (unsigned long)count_pp2, pp_C2_raw, getPP_C2());

    // =========================================================================
    // CP (Control Pilot) capture — store in rolling buffers based on target
    // Slot 0 (index%4==0) → CP1 (Connector 1, MEM_IDX_0, PA27)
    // Slot 1 (index%4==1) → CP2 (Connector 2, MEM_IDX_1, PA26)
    // =========================================================================
    switch (evseCPSampleTarget) {
    case 1:  // C1 Lo — store each slot 0 (CP1 state) sample
        for (uint32_t i = 3; i < ADC_FIFO_SAMPLES; i += 4) {
            evseCPLo[evseCPLoIdx] = adc0Samples[i] & 0x0FFF;
            evseCPLoIdx++;
            if (evseCPLoIdx >= AVG) evseCPLoIdx = 0;
        }
        break;

    case 2:  // C1 Hi — store each slot 0 (CP1 state) sample
        for (uint32_t i = 3; i < ADC_FIFO_SAMPLES; i += 4) {
            evseCPHi[evseCPHiIdx] = adc0Samples[i] & 0x0FFF;
            evseCPHiIdx++;
            if (evseCPHiIdx >= AVG) evseCPHiIdx = 0;
        }
        break;

    case 3:  // C2 Lo — store each slot 1 (CP2) sample
        for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i += 4) {
            evseCPLo_C1[evseCPLoIdx_C1] = adc0Samples[i] & 0x0FFF;
            evseCPLoIdx_C1++;
            if (evseCPLoIdx_C1 >= AVG) evseCPLoIdx_C1 = 0;
        }
        break;

    case 4:  // C2 Hi — store each slot 1 (CP2) sample
        for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i += 4) {
            evseCPHi_C1[evseCPHiIdx_C1] = adc0Samples[i] & 0x0FFF;
            evseCPHiIdx_C1++;
            if (evseCPHiIdx_C1 >= AVG) evseCPHiIdx_C1 = 0;
        }
        break;

    default:
        break;
    }

    evseCPSampleTarget = 0;
}

// void Adc::processSamples(CpChannel /*ch*/)
// {
//     // Trigger one DMA burst and wait for it
//     adc0Done = false;
//     DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)adc0Samples);
//     DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, ADC_FIFO_SAMPLES);
//     DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
//     DL_ADC12_startConversion(ADC12_0_INST);
//     while (!adc0Done) { __WFI(); }
 
//     // De-interleave: slot%3==0 → C1(PA27), slot%3==1 → C2(PA26), slot%3==2 → PP(PA25)
//     switch (evseCPSampleTarget) {
//     case 1:  // C1 Lo
//         for (uint32_t i = 2; i < ADC_FIFO_SAMPLES; i += 3) {
//             evseCPLo[evseCPLoIdx] = adc0Samples[i] & 0x0FFF;
//             if (++evseCPLoIdx >= AVG) evseCPLoIdx = 0;
//         }
//         break;
//     case 2:  // C1 Hi
//         for (uint32_t i = 2; i < ADC_FIFO_SAMPLES; i += 3) {
//             evseCPHi[evseCPHiIdx] = adc0Samples[i] & 0x0FFF;
//             if (++evseCPHiIdx >= AVG) evseCPHiIdx = 0;
//         }
//         break;
//     case 3:  // C2 Lo
//         for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i += 3) {
//             evseCPLo_C1[evseCPLoIdx_C1] = adc0Samples[i] & 0x0FFF;
//             if (++evseCPLoIdx_C1 >= AVG) evseCPLoIdx_C1 = 0;
//         }
//         break;
//     case 4:  // C2 Hi
//         for (uint32_t i = 0; i < ADC_FIFO_SAMPLES; i += 3) {
//             evseCPHi_C1[evseCPHiIdx_C1] = adc0Samples[i] & 0x0FFF;
//             if (++evseCPHiIdx_C1 >= AVG) evseCPHiIdx_C1 = 0;
//         }
//         break;
//     default: break;
//     }
//     evseCPSampleTarget = 0;
// }

// =============================================================================
// Voltage conversion
// =============================================================================

static float rawToWireVoltage(uint16_t raw)
{
    return ((((float)raw / 4095.f) - (24.9f / 44.9f)) * 10.f
            + (24.9f / 44.9f)) * 3.3f;
}

static float rawToWireVoltage_C2(uint16_t raw)
{
    return ((((float)raw / 4095.f) - (24.9f / 44.9f)) * 10.f
            + (24.9f / 44.9f)) * 3.3f;
}

void Adc::getEvseCPHi(float *out)
{
    uint16_t o[AVG];
    memcpy(o, evseCPHi, AVG * sizeof(uint16_t));

    // printf("[ADC DBG] getEvseCPHi RAW uint16: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%u ", i, o[i]);
    // printf("\n");

    for (uint8_t i = 0; i < AVG; i++) out[i] = rawToWireVoltage(o[i]);

    // printf("[ADC DBG] getEvseCPHi VOLTS: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%.2f ", i, out[i]);
    // printf("\n");
}

void Adc::getEvseCPLo(float *out)
{
    uint16_t o[AVG];
    memcpy(o, evseCPLo, AVG * sizeof(uint16_t));

    // printf("[ADC DBG] getEvseCPLo RAW uint16: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%u ", i, o[i]);
    // printf("\n");

    for (uint8_t i = 0; i < AVG; i++) out[i] = rawToWireVoltage(o[i]);

//     printf("[ADC DBG] getEvseCPLo VOLTS: ");
//     for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%.2f ", i, out[i]);
//     printf("\n");
}

void Adc::getEvseCPHi_C1(float *out)
{
    uint16_t o[AVG];
    memcpy(o, evseCPHi_C1, AVG * sizeof(uint16_t));

    // printf("[ADC DBG] getEvseCPHi_C1 RAW uint16: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%u ", i, o[i]);
    // printf("\n");

    for (uint8_t i = 0; i < AVG; i++) out[i] = rawToWireVoltage_C2(o[i]);

    // printf("[ADC DBG] getEvseCPHi_C1 VOLTS: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%.2f ", i, out[i]);
    // printf("\n");
}

void Adc::getEvseCPLo_C1(float *out)
{
    uint16_t o[AVG];
    memcpy(o, evseCPLo_C1, AVG * sizeof(uint16_t));

    // printf("[ADC DBG] getEvseCPLo_C1 RAW uint16: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%u ", i, o[i]);
    // printf("\n");

    for (uint8_t i = 0; i < AVG; i++) out[i] = rawToWireVoltage_C2(o[i]);

    // printf("[ADC DBG] getEvseCPLo_C1 VOLTS: ");
    // for (uint8_t i = 0; i < AVG; i++) printf("[%d]=%.2f ", i, out[i]);
    // printf("\n");
}

// =============================================================================
// IRQ handlers
// =============================================================================
extern "C" {

void ADC12_0_INST_IRQHandler(void)
{
    if (DL_ADC12_getPendingInterrupt(ADC12_0_INST) == DL_ADC12_IIDX_DMA_DONE)
    {
        Adc::instance->adc0Done = true;
        DL_ADC12_enableConversions(ADC12_0_INST);
    }
}

// void ADC12_1_INST_IRQHandler(void)
// {
//     if (DL_ADC12_getPendingInterrupt(ADC12_1_INST) == DL_ADC12_IIDX_DMA_DONE)
//     {
//         if (PT100::instance) PT100::instance->onDmaDone();
//         DL_ADC12_enableConversions(ADC12_1_INST);
//     }
// }

} // extern "C"

// =============================================================================
// Misc analog reads
// =============================================================================
float Adc::getEvsePP()      { return (evsePP      / 4095.0f) * 3.3f; }
float Adc::getSupply12V()   { return (supply12V   / 4095.0f) * (3.3f / 0.2f); }
float Adc::getSupplyN12V()  { return (supplyN12V  / 4095.0f) * 3.3f; }
float Adc::getTemperature() { return temperature; }

// =============================================================================
// PP (Proximity Pilot) reads — connector specific
// =============================================================================
float Adc::getPP_C1() {
    // Connector 1 PP (MEM_IDX_2, PA25) — convert raw ADC to voltage
    return (pp_C1_raw / 4095.0f) * 3.3f;
}

float Adc::getPP_C2() {
    // Connector 2 PP (MEM_IDX_3, PA24) — convert raw ADC to voltage
    return (pp_C2_raw / 4095.0f) * 3.3f;
}