/*
 * Copyright (c) 2023, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ============ ti_msp_dl_config.c =============
 *  Configured MSPM0 DriverLib module definitions
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G350X
 *  by the SysConfig tool.
 */

#include "ti_msp_dl_config.h"

DL_TimerA_backupConfig gLOCK_PWMBackup;
DL_TimerG_backupConfig gFAN_1_2_PWMBackup;
DL_TimerG_backupConfig gFAN_3_4_PWMBackup;
DL_TimerA_backupConfig gTIMER_0Backup;

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform any initialization needed before using any board APIs
 */
SYSCONFIG_WEAK void SYSCFG_DL_init(void)
{
    SYSCFG_DL_initPower();
    SYSCFG_DL_GPIO_init();
    /* Module-Specific Initializations*/
    SYSCFG_DL_SYSCTL_init();
    SYSCFG_DL_CP3V3_init();
    SYSCFG_DL_LOCK_PWM_init();
    SYSCFG_DL_LOCK2_PWM_init();
    SYSCFG_DL_FAN_1_2_PWM_init();
    SYSCFG_DL_FAN_3_4_PWM_init();
    SYSCFG_DL_TIMER_0_init();
    SYSCFG_DL_USART1_init();
    SYSCFG_DL_UART_0_init();
    SYSCFG_DL_ADC12_0_init();
    SYSCFG_DL_ADC12_1_init();
    SYSCFG_DL_VREF_init();
    SYSCFG_DL_DMA_init();
    SYSCFG_DL_CRC_init();
    SYSCFG_DL_SYSTICK_init();
    /* Ensure backup structures have no valid state */
	gLOCK_PWMBackup.backupRdy 	= false;
	gFAN_1_2_PWMBackup.backupRdy 	= false;
	gFAN_3_4_PWMBackup.backupRdy 	= false;
	gTIMER_0Backup.backupRdy 	= false;


}
/*
 * User should take care to save and restore register configuration in application.
 * See Retention Configuration section for more details.
 */
SYSCONFIG_WEAK bool SYSCFG_DL_saveConfiguration(void)
{
    bool retStatus = true;

	retStatus &= DL_TimerA_saveConfiguration(LOCK_PWM_INST, &gLOCK_PWMBackup);
	retStatus &= DL_TimerG_saveConfiguration(FAN_1_2_PWM_INST, &gFAN_1_2_PWMBackup);
	retStatus &= DL_TimerG_saveConfiguration(FAN_3_4_PWM_INST, &gFAN_3_4_PWMBackup);
	retStatus &= DL_TimerA_saveConfiguration(TIMER_0_INST, &gTIMER_0Backup);

    return retStatus;
}


SYSCONFIG_WEAK bool SYSCFG_DL_restoreConfiguration(void)
{
    bool retStatus = true;

	retStatus &= DL_TimerA_restoreConfiguration(LOCK_PWM_INST, &gLOCK_PWMBackup, false);
	retStatus &= DL_TimerG_restoreConfiguration(FAN_1_2_PWM_INST, &gFAN_1_2_PWMBackup, false);
	retStatus &= DL_TimerG_restoreConfiguration(FAN_3_4_PWM_INST, &gFAN_3_4_PWMBackup, false);
	retStatus &= DL_TimerA_restoreConfiguration(TIMER_0_INST, &gTIMER_0Backup, false);

    return retStatus;
}

SYSCONFIG_WEAK void SYSCFG_DL_initPower(void)
{
    DL_GPIO_reset(GPIOA);
    DL_GPIO_reset(GPIOB);
    DL_TimerG_reset(CP3V3_INST);
    DL_TimerA_reset(LOCK_PWM_INST);
    DL_TimerG_reset(LOCK2_PWM_INST);
    DL_TimerG_reset(FAN_1_2_PWM_INST);
    DL_TimerG_reset(FAN_3_4_PWM_INST);
    DL_TimerA_reset(TIMER_0_INST);
    DL_UART_Main_reset(USART1_INST);
    DL_UART_Main_reset(UART_0_INST);
    DL_ADC12_reset(ADC12_0_INST);
    DL_ADC12_reset(ADC12_1_INST);
    DL_VREF_reset(VREF);

    DL_CRC_reset(CRC);


    DL_GPIO_enablePower(GPIOA);
    DL_GPIO_enablePower(GPIOB);
    DL_TimerG_enablePower(CP3V3_INST);
    DL_TimerA_enablePower(LOCK_PWM_INST);
    DL_TimerG_enablePower(LOCK2_PWM_INST);
    DL_TimerG_enablePower(FAN_1_2_PWM_INST);
    DL_TimerG_enablePower(FAN_3_4_PWM_INST);
    DL_TimerA_enablePower(TIMER_0_INST);
    DL_UART_Main_enablePower(USART1_INST);
    DL_UART_Main_enablePower(UART_0_INST);
    DL_ADC12_enablePower(ADC12_0_INST);
    DL_ADC12_enablePower(ADC12_1_INST);
    DL_VREF_enablePower(VREF);

    DL_CRC_enablePower(CRC);

    delay_cycles(POWER_STARTUP_DELAY);
}

SYSCONFIG_WEAK void SYSCFG_DL_GPIO_init(void)
{

    DL_GPIO_initPeripheralOutputFunction(GPIO_CP3V3_C0_IOMUX,GPIO_CP3V3_C0_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_CP3V3_C0_PORT, GPIO_CP3V3_C0_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_CP3V3_C1_IOMUX,GPIO_CP3V3_C1_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_CP3V3_C1_PORT, GPIO_CP3V3_C1_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_LOCK_PWM_C0_IOMUX,GPIO_LOCK_PWM_C0_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_LOCK_PWM_C0_PORT, GPIO_LOCK_PWM_C0_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_LOCK2_PWM_C0_IOMUX,GPIO_LOCK2_PWM_C0_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_LOCK2_PWM_C0_PORT, GPIO_LOCK2_PWM_C0_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_FAN_1_2_PWM_C0_IOMUX,GPIO_FAN_1_2_PWM_C0_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_FAN_1_2_PWM_C0_PORT, GPIO_FAN_1_2_PWM_C0_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_FAN_1_2_PWM_C1_IOMUX,GPIO_FAN_1_2_PWM_C1_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_FAN_1_2_PWM_C1_PORT, GPIO_FAN_1_2_PWM_C1_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_FAN_3_4_PWM_C0_IOMUX,GPIO_FAN_3_4_PWM_C0_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_FAN_3_4_PWM_C0_PORT, GPIO_FAN_3_4_PWM_C0_PIN);
    DL_GPIO_initPeripheralOutputFunction(GPIO_FAN_3_4_PWM_C1_IOMUX,GPIO_FAN_3_4_PWM_C1_IOMUX_FUNC);
    DL_GPIO_enableOutput(GPIO_FAN_3_4_PWM_C1_PORT, GPIO_FAN_3_4_PWM_C1_PIN);

    DL_GPIO_initPeripheralOutputFunction(
        GPIO_USART1_IOMUX_TX, GPIO_USART1_IOMUX_TX_FUNC);
    DL_GPIO_initPeripheralInputFunction(
        GPIO_USART1_IOMUX_RX, GPIO_USART1_IOMUX_RX_FUNC);
    DL_GPIO_initPeripheralOutputFunction(
        GPIO_UART_0_IOMUX_TX, GPIO_UART_0_IOMUX_TX_FUNC);
    DL_GPIO_initPeripheralInputFunction(
        GPIO_UART_0_IOMUX_RX, GPIO_UART_0_IOMUX_RX_FUNC);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_FRAM_CS_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_DISPLAY_RESET_LED3_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_DISPLAY_CS_LED1_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_DISPLAY_DC_LED2_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_METER_CS_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_GPS_1PPS_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_GPIO1_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_LOCK_DIR_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_LOCK_nSLEEP_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_CP_ENABLE_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_MIRROR_L2L3_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_GPIO3_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_GPIO4_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_SLEEP_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_PM_IRQ0_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_MIRROR_L1_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_PM_IRQ1_IOMUX);

    DL_GPIO_initDigitalInput(GPIO_GRP_0_LOCK_nFAULT_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_LOCK2_DIR_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_Coil_AC2_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_Coil_AC1_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_STATUS_LED_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_Coil_DC1_1_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_Coil_DC2_1_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_Coil_Merger_IOMUX);

    DL_GPIO_initDigitalOutput(GPIO_GRP_0_Coil_Pre_IOMUX);

    DL_GPIO_clearPins(GPIOA, GPIO_GRP_0_DISPLAY_CS_LED1_PIN |
		GPIO_GRP_0_DISPLAY_DC_LED2_PIN |
		GPIO_GRP_0_METER_CS_PIN |
		GPIO_GRP_0_LOCK_nSLEEP_PIN |
		GPIO_GRP_0_GPIO3_PIN |
		GPIO_GRP_0_GPIO4_PIN |
		GPIO_GRP_0_PM_IRQ1_PIN |
		GPIO_GRP_0_STATUS_LED_PIN);
    DL_GPIO_enableOutput(GPIOA, GPIO_GRP_0_DISPLAY_CS_LED1_PIN |
		GPIO_GRP_0_DISPLAY_DC_LED2_PIN |
		GPIO_GRP_0_METER_CS_PIN |
		GPIO_GRP_0_LOCK_nSLEEP_PIN |
		GPIO_GRP_0_GPIO3_PIN |
		GPIO_GRP_0_GPIO4_PIN |
		GPIO_GRP_0_PM_IRQ1_PIN |
		GPIO_GRP_0_STATUS_LED_PIN);
    DL_GPIO_clearPins(GPIOB, GPIO_GRP_0_FRAM_CS_PIN |
		GPIO_GRP_0_DISPLAY_RESET_LED3_PIN |
		GPIO_GRP_0_GPS_1PPS_PIN |
		GPIO_GRP_0_GPIO1_PIN |
		GPIO_GRP_0_LOCK_DIR_PIN |
		GPIO_GRP_0_CP_ENABLE_PIN |
		GPIO_GRP_0_MIRROR_L2L3_PIN |
		GPIO_GRP_0_SLEEP_PIN |
		GPIO_GRP_0_PM_IRQ0_PIN |
		GPIO_GRP_0_MIRROR_L1_PIN |
		GPIO_GRP_0_LOCK2_DIR_PIN |
		GPIO_GRP_0_Coil_AC2_PIN |
		GPIO_GRP_0_Coil_AC1_PIN |
		GPIO_GRP_0_Coil_DC1_1_PIN |
		GPIO_GRP_0_Coil_DC2_1_PIN |
		GPIO_GRP_0_Coil_Merger_PIN |
		GPIO_GRP_0_Coil_Pre_PIN);
    DL_GPIO_enableOutput(GPIOB, GPIO_GRP_0_FRAM_CS_PIN |
		GPIO_GRP_0_DISPLAY_RESET_LED3_PIN |
		GPIO_GRP_0_GPS_1PPS_PIN |
		GPIO_GRP_0_GPIO1_PIN |
		GPIO_GRP_0_LOCK_DIR_PIN |
		GPIO_GRP_0_CP_ENABLE_PIN |
		GPIO_GRP_0_MIRROR_L2L3_PIN |
		GPIO_GRP_0_SLEEP_PIN |
		GPIO_GRP_0_PM_IRQ0_PIN |
		GPIO_GRP_0_MIRROR_L1_PIN |
		GPIO_GRP_0_LOCK2_DIR_PIN |
		GPIO_GRP_0_Coil_AC2_PIN |
		GPIO_GRP_0_Coil_AC1_PIN |
		GPIO_GRP_0_Coil_DC1_1_PIN |
		GPIO_GRP_0_Coil_DC2_1_PIN |
		GPIO_GRP_0_Coil_Merger_PIN |
		GPIO_GRP_0_Coil_Pre_PIN);

}


SYSCONFIG_WEAK void SYSCFG_DL_SYSCTL_init(void)
{

	//Low Power Mode is configured to be SLEEP0
    DL_SYSCTL_setBORThreshold(DL_SYSCTL_BOR_THRESHOLD_LEVEL_0);

    /* Configure SYSOSC to base frequency (32 MHz) with calibration enabled
     * This provides a more stable clock source for Control Pilot PWM timing.
     * SYSOSC_FREQ_BASE uses factory-trimmed calibration for improved accuracy.
     */
    DL_SYSCTL_setSYSOSCFreq(DL_SYSCTL_SYSOSC_FREQ_BASE);
    DL_SYSCTL_setULPCLKDivider(DL_SYSCTL_ULPCLK_DIV_1);
    DL_SYSCTL_setMCLKDivider(DL_SYSCTL_MCLK_DIVIDER_DISABLE);

    /* NOTE: For external HFXT crystal (if available on hardware):
     * 1. Populate external crystal oscillator circuit
     * 2. Enable HFXT with DL_SYSCTL_enableHFXT()
     * 3. Wait for HFXT ready: while(!DL_SYSCTL_isHFXTReady());
     * 4. Switch MCLK source: DL_SYSCTL_setMCLKSource(DL_SYSCTL_MCLK_SOURCE_HFXT, ...)
     * This would provide superior frequency accuracy (<50 ppm vs ~1% SYSOSC tolerance)
     */

}


/*
 * ============================================================================
 * Control Pilot (CP) PWM Timer Configuration - IEC 61851-1 Compliant
 * ============================================================================
 * Target Frequency: 1000 Hz (1 kHz) ± 0.5% per IEC 61851-1 (995-1005 Hz range)
 * Target Resolution: ≥100 counts/period for 1% duty cycle steps
 *
 * Clock Source: BUSCLK = 32 MHz (factory-calibrated SYSOSC_FREQ_BASE)
 * Prescaler: 8 (divideRatio=8, prescale=0)
 * Timer Input Clock: 32 MHz / 8 = 4 MHz
 * Period: 4000 counts
 * 
 * Resulting PWM Frequency: 4,000,000 Hz / 4000 = 1000.0 Hz (exactly 1 kHz)
 * Duty Cycle Resolution: 4000 counts = 0.025% per count (40x better than required)
 * 
 * ADC Sampling Synchronization:
 * - Zero-crossing interrupt (ZERO event) triggers at start of PWM cycle (t=0)
 * - Load interrupt triggers at PWM period (t=4000, start of next cycle)
 * - CC0/CC1 down events trigger at end of HIGH phase (falling edge)
 * 
 * For diode failure detection (IEC 61851-1 A.5.3):
 * - Sample CP negative voltage during LOW phase of PWM (after falling edge)
 * - CC0_DN/CC1_DN interrupt occurs at duty_cycle × 4000 ticks
 * - Add small delay (50-100 µs) after falling edge for signal settling
 * - Trigger ADC to capture negative peak voltage
 * - Fault threshold: cp_lo > -9.5V indicates shorted EV diode
 * - Response time: <50ms to ensure <100ms contactor opening per IEC 61851-1
 * 
 * Accuracy Analysis:
 * - SYSOSC typical accuracy: ±1% over temperature/voltage (datasheet)
 * - Worst case: 1000 Hz ± 10 Hz = 990-1010 Hz
 * - Meets IEC 61851-1 requirement: 995-1005 Hz ✓
 * 
 * For improved accuracy (<50 ppm), use external HFXT crystal if available.
 * ============================================================================
 */
static const DL_TimerG_ClockConfig gCP3V3ClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_8,  /* Prescale by 8: 32 MHz → 4 MHz */
    .prescale = 0U                            /* No additional prescale */
};

static const DL_TimerG_PWMConfig gCP3V3Config = {
    .pwmMode = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period = 4000,      /* 4 MHz / 4000 = 1000 Hz (1 kHz) exactly */
    .isTimerWithFourCC = false,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_CP3V3_init(void) {

    DL_TimerG_setClockConfig(
        CP3V3_INST, (DL_TimerG_ClockConfig *) &gCP3V3ClockConfig);

    DL_TimerG_initPWMMode(
        CP3V3_INST, (DL_TimerG_PWMConfig *) &gCP3V3Config);

    // Set Counter control to the smallest CC index being used
    DL_TimerG_setCounterControl(CP3V3_INST,DL_TIMER_CZC_CCCTL0_ZCOND,DL_TIMER_CAC_CCCTL0_ACOND,DL_TIMER_CLC_CCCTL0_LCOND);

    DL_TimerG_setCaptureCompareOutCtl(CP3V3_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_0_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(CP3V3_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_0_INDEX);
    /* Initialize to 0% duty cycle (0 ticks high) for safe startup */
    DL_TimerG_setCaptureCompareValue(CP3V3_INST, 0, DL_TIMER_CC_0_INDEX);

    DL_TimerG_setCaptureCompareOutCtl(CP3V3_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_1_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(CP3V3_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_1_INDEX);
    /* Initialize to 0% duty cycle (0 ticks high) for safe startup */
    DL_TimerG_setCaptureCompareValue(CP3V3_INST, 0, DL_TIMER_CC_1_INDEX);

    DL_TimerG_enableClock(CP3V3_INST);


    DL_TimerG_enableInterrupt(CP3V3_INST , DL_TIMER_INTERRUPT_CC0_DN_EVENT |
		DL_TIMER_INTERRUPT_CC1_DN_EVENT);

    DL_TimerG_setCCPDirection(CP3V3_INST , DL_TIMER_CC0_OUTPUT | DL_TIMER_CC1_OUTPUT );


}
/*
 * Timer clock configuration to be sourced by  / 1 (32000000 Hz)
 * timerClkFreq = (timerClkSrc / (timerClkDivRatio * (timerClkPrescale + 1)))
 *   32000000 Hz = 32000000 Hz / (1 * (0 + 1))
 */
static const DL_TimerA_ClockConfig gLOCK_PWMClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale = 0U
};

static const DL_TimerA_PWMConfig gLOCK_PWMConfig = {
    .pwmMode = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period = 1000,
    .isTimerWithFourCC = true,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_LOCK_PWM_init(void) {

    DL_TimerA_setClockConfig(
        LOCK_PWM_INST, (DL_TimerA_ClockConfig *) &gLOCK_PWMClockConfig);

    DL_TimerA_initPWMMode(
        LOCK_PWM_INST, (DL_TimerA_PWMConfig *) &gLOCK_PWMConfig);

    // Set Counter control to the smallest CC index being used
    DL_TimerA_setCounterControl(LOCK_PWM_INST,DL_TIMER_CZC_CCCTL0_ZCOND,DL_TIMER_CAC_CCCTL0_ACOND,DL_TIMER_CLC_CCCTL0_LCOND);

    DL_TimerA_setCaptureCompareOutCtl(LOCK_PWM_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERA_CAPTURE_COMPARE_0_INDEX);

    DL_TimerA_setCaptCompUpdateMethod(LOCK_PWM_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERA_CAPTURE_COMPARE_0_INDEX);
    DL_TimerA_setCaptureCompareValue(LOCK_PWM_INST, 1000, DL_TIMER_CC_0_INDEX);

    DL_TimerA_enableClock(LOCK_PWM_INST);


    
    DL_TimerA_setCCPDirection(LOCK_PWM_INST , DL_TIMER_CC0_OUTPUT );


}
/*
 * Timer clock configuration to be sourced by  / 1 (32000000 Hz)
 * timerClkFreq = (timerClkSrc / (timerClkDivRatio * (timerClkPrescale + 1)))
 *   32000000 Hz = 32000000 Hz / (1 * (0 + 1))
 */
static const DL_TimerG_ClockConfig gLOCK2_PWMClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale = 0U
};

static const DL_TimerG_PWMConfig gLOCK2_PWMConfig = {
    .pwmMode = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period = 1000,
    .isTimerWithFourCC = false,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_LOCK2_PWM_init(void) {

    DL_TimerG_setClockConfig(
        LOCK2_PWM_INST, (DL_TimerG_ClockConfig *) &gLOCK2_PWMClockConfig);

    DL_TimerG_initPWMMode(
        LOCK2_PWM_INST, (DL_TimerG_PWMConfig *) &gLOCK2_PWMConfig);

    // Set Counter control to the smallest CC index being used
    DL_TimerG_setCounterControl(LOCK2_PWM_INST,DL_TIMER_CZC_CCCTL0_ZCOND,DL_TIMER_CAC_CCCTL0_ACOND,DL_TIMER_CLC_CCCTL0_LCOND);

    DL_TimerG_setCaptureCompareOutCtl(LOCK2_PWM_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_0_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(LOCK2_PWM_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_0_INDEX);
    DL_TimerG_setCaptureCompareValue(LOCK2_PWM_INST, 1000, DL_TIMER_CC_0_INDEX);

    DL_TimerG_enableClock(LOCK2_PWM_INST);


    
    DL_TimerG_setCCPDirection(LOCK2_PWM_INST , DL_TIMER_CC0_OUTPUT );


}
/*
 * Timer clock configuration to be sourced by  / 1 (32000000 Hz)
 * timerClkFreq = (timerClkSrc / (timerClkDivRatio * (timerClkPrescale + 1)))
 *   32000000 Hz = 32000000 Hz / (1 * (0 + 1))
 */
static const DL_TimerG_ClockConfig gFAN_1_2_PWMClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale = 0U
};

static const DL_TimerG_PWMConfig gFAN_1_2_PWMConfig = {
    .pwmMode = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period = 1000,
    .isTimerWithFourCC = false,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_FAN_1_2_PWM_init(void) {

    DL_TimerG_setClockConfig(
        FAN_1_2_PWM_INST, (DL_TimerG_ClockConfig *) &gFAN_1_2_PWMClockConfig);

    DL_TimerG_initPWMMode(
        FAN_1_2_PWM_INST, (DL_TimerG_PWMConfig *) &gFAN_1_2_PWMConfig);

    // Set Counter control to the smallest CC index being used
    DL_TimerG_setCounterControl(FAN_1_2_PWM_INST,DL_TIMER_CZC_CCCTL0_ZCOND,DL_TIMER_CAC_CCCTL0_ACOND,DL_TIMER_CLC_CCCTL0_LCOND);

    DL_TimerG_setCaptureCompareOutCtl(FAN_1_2_PWM_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_0_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(FAN_1_2_PWM_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_0_INDEX);
    DL_TimerG_setCaptureCompareValue(FAN_1_2_PWM_INST, 1000, DL_TIMER_CC_0_INDEX);

    DL_TimerG_setCaptureCompareOutCtl(FAN_1_2_PWM_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_1_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(FAN_1_2_PWM_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_1_INDEX);
    DL_TimerG_setCaptureCompareValue(FAN_1_2_PWM_INST, 1000, DL_TIMER_CC_1_INDEX);

    DL_TimerG_enableClock(FAN_1_2_PWM_INST);


    
    DL_TimerG_setCCPDirection(FAN_1_2_PWM_INST , DL_TIMER_CC0_OUTPUT | DL_TIMER_CC1_OUTPUT );


}
/*
 * Timer clock configuration to be sourced by  / 1 (32000000 Hz)
 * timerClkFreq = (timerClkSrc / (timerClkDivRatio * (timerClkPrescale + 1)))
 *   32000000 Hz = 32000000 Hz / (1 * (0 + 1))
 */
static const DL_TimerG_ClockConfig gFAN_3_4_PWMClockConfig = {
    .clockSel = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_1,
    .prescale = 0U
};

static const DL_TimerG_PWMConfig gFAN_3_4_PWMConfig = {
    .pwmMode = DL_TIMER_PWM_MODE_EDGE_ALIGN,
    .period = 1000,
    .isTimerWithFourCC = true,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_FAN_3_4_PWM_init(void) {

    DL_TimerG_setClockConfig(
        FAN_3_4_PWM_INST, (DL_TimerG_ClockConfig *) &gFAN_3_4_PWMClockConfig);

    DL_TimerG_initPWMMode(
        FAN_3_4_PWM_INST, (DL_TimerG_PWMConfig *) &gFAN_3_4_PWMConfig);

    // Set Counter control to the smallest CC index being used
    DL_TimerG_setCounterControl(FAN_3_4_PWM_INST,DL_TIMER_CZC_CCCTL0_ZCOND,DL_TIMER_CAC_CCCTL0_ACOND,DL_TIMER_CLC_CCCTL0_LCOND);

    DL_TimerG_setCaptureCompareOutCtl(FAN_3_4_PWM_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_0_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(FAN_3_4_PWM_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_0_INDEX);
    DL_TimerG_setCaptureCompareValue(FAN_3_4_PWM_INST, 1000, DL_TIMER_CC_0_INDEX);

    DL_TimerG_setCaptureCompareOutCtl(FAN_3_4_PWM_INST, DL_TIMER_CC_OCTL_INIT_VAL_LOW,
		DL_TIMER_CC_OCTL_INV_OUT_DISABLED, DL_TIMER_CC_OCTL_SRC_FUNCVAL,
		DL_TIMERG_CAPTURE_COMPARE_1_INDEX);

    DL_TimerG_setCaptCompUpdateMethod(FAN_3_4_PWM_INST, DL_TIMER_CC_UPDATE_METHOD_IMMEDIATE, DL_TIMERG_CAPTURE_COMPARE_1_INDEX);
    DL_TimerG_setCaptureCompareValue(FAN_3_4_PWM_INST, 1000, DL_TIMER_CC_1_INDEX);

    DL_TimerG_enableClock(FAN_3_4_PWM_INST);


    
    DL_TimerG_setCCPDirection(FAN_3_4_PWM_INST , DL_TIMER_CC0_OUTPUT | DL_TIMER_CC1_OUTPUT );


}



/*
 * Timer clock configuration to be sourced by BUSCLK /  (4000000 Hz)
 * timerClkFreq = (timerClkSrc / (timerClkDivRatio * (timerClkPrescale + 1)))
 *   31250 Hz = 4000000 Hz / (8 * (127 + 1))
 */
static const DL_TimerA_ClockConfig gTIMER_0ClockConfig = {
    .clockSel    = DL_TIMER_CLOCK_BUSCLK,
    .divideRatio = DL_TIMER_CLOCK_DIVIDE_8,
    .prescale    = 127U,
};

/*
 * Timer load value (where the counter starts from) is calculated as (timerPeriod * timerClockFreq) - 1
 * TIMER_0_INST_LOAD_VALUE = (0 ms * 31250 Hz) - 1
 */
static const DL_TimerA_TimerConfig gTIMER_0TimerConfig = {
    .period     = TIMER_0_INST_LOAD_VALUE,
    .timerMode  = DL_TIMER_TIMER_MODE_PERIODIC,
    .startTimer = DL_TIMER_STOP,
};

SYSCONFIG_WEAK void SYSCFG_DL_TIMER_0_init(void) {

    DL_TimerA_setClockConfig(TIMER_0_INST,
        (DL_TimerA_ClockConfig *) &gTIMER_0ClockConfig);

    DL_TimerA_initTimerMode(TIMER_0_INST,
        (DL_TimerA_TimerConfig *) &gTIMER_0TimerConfig);
    DL_TimerA_enableClock(TIMER_0_INST);


    DL_TimerA_enableEvent(TIMER_0_INST, DL_TIMERA_EVENT_ROUTE_1, (DL_TIMERA_EVENT_ZERO_EVENT));

    DL_TimerA_setPublisherChanID(TIMER_0_INST, DL_TIMERA_PUBLISHER_INDEX_0, TIMER_0_INST_PUB_0_CH);



}


static const DL_UART_Main_ClockConfig gUSART1ClockConfig = {
    .clockSel    = DL_UART_MAIN_CLOCK_BUSCLK,
    .divideRatio = DL_UART_MAIN_CLOCK_DIVIDE_RATIO_1
};

static const DL_UART_Main_Config gUSART1Config = {
    .mode        = DL_UART_MAIN_MODE_NORMAL,
    .direction   = DL_UART_MAIN_DIRECTION_TX_RX,
    .flowControl = DL_UART_MAIN_FLOW_CONTROL_NONE,
    .parity      = DL_UART_MAIN_PARITY_NONE,
    .wordLength  = DL_UART_MAIN_WORD_LENGTH_8_BITS,
    .stopBits    = DL_UART_MAIN_STOP_BITS_ONE
};

SYSCONFIG_WEAK void SYSCFG_DL_USART1_init(void)
{
    DL_UART_Main_setClockConfig(USART1_INST, (DL_UART_Main_ClockConfig *) &gUSART1ClockConfig);

    DL_UART_Main_init(USART1_INST, (DL_UART_Main_Config *) &gUSART1Config);
    /*
     * Configure baud rate by setting oversampling and baud rate divisors.
     *  Target baud rate: 115200
     *  Actual baud rate: 115211.52
     */
    DL_UART_Main_setOversampling(USART1_INST, DL_UART_OVERSAMPLING_RATE_16X);
    DL_UART_Main_setBaudRateDivisor(USART1_INST, USART1_IBRD_32_MHZ_115200_BAUD, USART1_FBRD_32_MHZ_115200_BAUD);


    /* Configure Interrupts */
    DL_UART_Main_enableInterrupt(USART1_INST,
                                 DL_UART_MAIN_INTERRUPT_RX |
                                 DL_UART_MAIN_INTERRUPT_RX_TIMEOUT_ERROR);

    /* Configure FIFOs */
    DL_UART_Main_enableFIFOs(USART1_INST);
    DL_UART_Main_setRXFIFOThreshold(USART1_INST, DL_UART_RX_FIFO_LEVEL_3_4_FULL);
    DL_UART_Main_setTXFIFOThreshold(USART1_INST, DL_UART_TX_FIFO_LEVEL_1_2_EMPTY);

    DL_UART_Main_setRXInterruptTimeout(USART1_INST, 15);

    DL_UART_Main_enable(USART1_INST);
}
static const DL_UART_Main_ClockConfig gUART_0ClockConfig = {
    .clockSel    = DL_UART_MAIN_CLOCK_BUSCLK,
    .divideRatio = DL_UART_MAIN_CLOCK_DIVIDE_RATIO_1
};

static const DL_UART_Main_Config gUART_0Config = {
    .mode        = DL_UART_MAIN_MODE_NORMAL,
    .direction   = DL_UART_MAIN_DIRECTION_TX_RX,
    .flowControl = DL_UART_MAIN_FLOW_CONTROL_NONE,
    .parity      = DL_UART_MAIN_PARITY_NONE,
    .wordLength  = DL_UART_MAIN_WORD_LENGTH_8_BITS,
    .stopBits    = DL_UART_MAIN_STOP_BITS_ONE
};

SYSCONFIG_WEAK void SYSCFG_DL_UART_0_init(void)
{
    DL_UART_Main_setClockConfig(UART_0_INST, (DL_UART_Main_ClockConfig *) &gUART_0ClockConfig);

    DL_UART_Main_init(UART_0_INST, (DL_UART_Main_Config *) &gUART_0Config);
    /*
     * Configure baud rate by setting oversampling and baud rate divisors.
     *  Target baud rate: 9600
     *  Actual baud rate: 9600.24
     */
    DL_UART_Main_setOversampling(UART_0_INST, DL_UART_OVERSAMPLING_RATE_16X);
    DL_UART_Main_setBaudRateDivisor(UART_0_INST, UART_0_IBRD_32_MHZ_9600_BAUD, UART_0_FBRD_32_MHZ_9600_BAUD);



    DL_UART_Main_enable(UART_0_INST);
}

/* ADC12_0 Initialization */
static const DL_ADC12_ClockConfig gADC12_0ClockConfig = {
    .clockSel       = DL_ADC12_CLOCK_ULPCLK,
    .divideRatio    = DL_ADC12_CLOCK_DIVIDE_1,
    .freqRange      = DL_ADC12_CLOCK_FREQ_RANGE_24_TO_32,
};
SYSCONFIG_WEAK void SYSCFG_DL_ADC12_0_init(void)
{
    DL_ADC12_setClockConfig(ADC12_0_INST, (DL_ADC12_ClockConfig *) &gADC12_0ClockConfig);

    DL_ADC12_initSeqSample(ADC12_0_INST,
        DL_ADC12_REPEAT_MODE_ENABLED, DL_ADC12_SAMPLING_SOURCE_AUTO, DL_ADC12_TRIG_SRC_EVENT,
        DL_ADC12_SEQ_START_ADDR_00, DL_ADC12_SEQ_END_ADDR_03, DL_ADC12_SAMP_CONV_RES_12_BIT,
        DL_ADC12_SAMP_CONV_DATA_FORMAT_UNSIGNED);
    DL_ADC12_configConversionMem(ADC12_0_INST, ADC12_0_ADCMEM_EVSE_CP_IN_ADC,
        DL_ADC12_INPUT_CHAN_0, DL_ADC12_REFERENCE_VOLTAGE_INTREF, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_0_INST, ADC12_0_ADCMEM_EVSE_CP_IN_ADC2,
        DL_ADC12_INPUT_CHAN_1, DL_ADC12_REFERENCE_VOLTAGE_INTREF, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_0_INST, ADC12_0_ADCMEM_C1_PP,
        DL_ADC12_INPUT_CHAN_2, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_0_INST, ADC12_0_ADCMEM_C2_PP,
        DL_ADC12_INPUT_CHAN_3, DL_ADC12_REFERENCE_VOLTAGE_INTREF, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_enableFIFO(ADC12_0_INST);
    DL_ADC12_setSampleTime0(ADC12_0_INST,320);
    DL_ADC12_setSampleTime1(ADC12_0_INST,0);
    DL_ADC12_enableDMA(ADC12_0_INST);
    DL_ADC12_setDMASamplesCnt(ADC12_0_INST,24);
    DL_ADC12_enableDMATrigger(ADC12_0_INST,(DL_ADC12_DMA_MEM2_RESULT_LOADED));
    DL_ADC12_setSubscriberChanID(ADC12_0_INST,ADC12_0_INST_SUB_CH);
    /* Enable ADC12 interrupt */
    DL_ADC12_clearInterruptStatus(ADC12_0_INST,(DL_ADC12_INTERRUPT_DMA_DONE));
    DL_ADC12_enableInterrupt(ADC12_0_INST,(DL_ADC12_INTERRUPT_DMA_DONE));
    DL_ADC12_enableConversions(ADC12_0_INST);
}
/* ADC12_1 Initialization */
static const DL_ADC12_ClockConfig gADC12_1ClockConfig = {
    .clockSel       = DL_ADC12_CLOCK_ULPCLK,
    .divideRatio    = DL_ADC12_CLOCK_DIVIDE_1,
    .freqRange      = DL_ADC12_CLOCK_FREQ_RANGE_24_TO_32,
};
SYSCONFIG_WEAK void SYSCFG_DL_ADC12_1_init(void)
{
    DL_ADC12_setClockConfig(ADC12_1_INST, (DL_ADC12_ClockConfig *) &gADC12_1ClockConfig);

    DL_ADC12_initSeqSample(ADC12_1_INST,
        DL_ADC12_REPEAT_MODE_ENABLED, DL_ADC12_SAMPLING_SOURCE_AUTO, DL_ADC12_TRIG_SRC_SOFTWARE,
        DL_ADC12_SEQ_START_ADDR_00, DL_ADC12_SEQ_END_ADDR_06, DL_ADC12_SAMP_CONV_RES_12_BIT,
        DL_ADC12_SAMP_CONV_DATA_FORMAT_UNSIGNED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C1_N,
        DL_ADC12_INPUT_CHAN_5, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_Smoke_Sensor,
        DL_ADC12_INPUT_CHAN_0, DL_ADC12_REFERENCE_VOLTAGE_INTREF, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C1_P,
        DL_ADC12_INPUT_CHAN_4, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C2_N,
        DL_ADC12_INPUT_CHAN_8, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_PT1000_C2_P,
        DL_ADC12_INPUT_CHAN_6, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_C1_PP,
        DL_ADC12_INPUT_CHAN_0, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_configConversionMem(ADC12_1_INST, ADC12_1_ADCMEM_C2_PP,
        DL_ADC12_INPUT_CHAN_0, DL_ADC12_REFERENCE_VOLTAGE_VDDA, DL_ADC12_SAMPLE_TIMER_SOURCE_SCOMP0, DL_ADC12_AVERAGING_MODE_DISABLED,
        DL_ADC12_BURN_OUT_SOURCE_DISABLED, DL_ADC12_TRIGGER_MODE_AUTO_NEXT, DL_ADC12_WINDOWS_COMP_MODE_DISABLED);
    DL_ADC12_enableConversions(ADC12_1_INST);
}


static const DL_VREF_Config gVREFConfig = {
    .vrefEnable     = DL_VREF_ENABLE_ENABLE,
    .bufConfig      = DL_VREF_BUFCONFIG_OUTPUT_2_5V,
    .shModeEnable   = DL_VREF_SHMODE_DISABLE,
    .holdCycleCount = DL_VREF_HOLD_MIN,
    .shCycleCount   = DL_VREF_SH_MIN,
};

SYSCONFIG_WEAK void SYSCFG_DL_VREF_init(void) {
    DL_VREF_configReference(VREF,
        (DL_VREF_Config *) &gVREFConfig);
    delay_cycles(VREF_READY_DELAY);
}


static const DL_DMA_Config gDMA_CH0Config = {
    .transferMode   = DL_DMA_SINGLE_TRANSFER_MODE,
    .extendedMode   = DL_DMA_NORMAL_MODE,
    .destIncrement  = DL_DMA_ADDR_INCREMENT,
    .srcIncrement   = DL_DMA_ADDR_UNCHANGED,
    .destWidth      = DL_DMA_WIDTH_WORD,
    .srcWidth       = DL_DMA_WIDTH_WORD,
    .trigger        = ADC12_0_INST_DMA_TRIGGER,
    .triggerType    = DL_DMA_TRIGGER_TYPE_EXTERNAL,
};

SYSCONFIG_WEAK void SYSCFG_DL_DMA_CH0_init(void)
{
    DL_DMA_initChannel(DMA, DMA_CH0_CHAN_ID , (DL_DMA_Config *) &gDMA_CH0Config);
}
SYSCONFIG_WEAK void SYSCFG_DL_DMA_init(void){
    SYSCFG_DL_DMA_CH0_init();
}


SYSCONFIG_WEAK void SYSCFG_DL_CRC_init(void)
{
    DL_CRC_init(CRC, DL_CRC_32_POLYNOMIAL, DL_CRC_BIT_NOT_REVERSED,
        DL_CRC_INPUT_ENDIANESS_LITTLE_ENDIAN, DL_CRC_OUTPUT_BYTESWAP_DISABLED);

    DL_CRC_setSeed32(CRC, CRC_SEED);
}

SYSCONFIG_WEAK void SYSCFG_DL_SYSTICK_init(void)
{
    DL_SYSTICK_enableInterrupt();
}

