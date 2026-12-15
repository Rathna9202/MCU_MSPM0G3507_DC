/*
 * Copyright (c) 2023, Texas Instruments Incorporated - http://www.ti.com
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
 *  ============ ti_msp_dl_config.h =============
 *  Configured MSPM0 DriverLib module declarations
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G350X
 *  by the SysConfig tool.
 */
#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G350X
#define CONFIG_MSPM0G3507

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform all required MSP DL initialization
 *
 *  This function should be called once at a point before any use of
 *  MSP DL.
 */


/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)


#define CPUCLK_FREQ                                                     32000000



/* Defines for CP3V3 */
#define CP3V3_INST                                                         TIMG0
#define CP3V3_INST_IRQHandler                                   TIMG0_IRQHandler
#define CP3V3_INST_INT_IRQN                                     (TIMG0_INT_IRQn)
#define CP3V3_INST_CLK_FREQ                                             32000000
/* GPIO defines for channel 0 */
#define GPIO_CP3V3_C0_PORT                                                 GPIOB
#define GPIO_CP3V3_C0_PIN                                         DL_GPIO_PIN_10
#define GPIO_CP3V3_C0_IOMUX                                      (IOMUX_PINCM27)
#define GPIO_CP3V3_C0_IOMUX_FUNC                     IOMUX_PINCM27_PF_TIMG0_CCP0
#define GPIO_CP3V3_C0_IDX                                    DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_CP3V3_C1_PORT                                                 GPIOA
#define GPIO_CP3V3_C1_PIN                                         DL_GPIO_PIN_13
#define GPIO_CP3V3_C1_IOMUX                                      (IOMUX_PINCM35)
#define GPIO_CP3V3_C1_IOMUX_FUNC                     IOMUX_PINCM35_PF_TIMG0_CCP1
#define GPIO_CP3V3_C1_IDX                                    DL_TIMER_CC_1_INDEX

/* Defines for LOCK_PWM */
#define LOCK_PWM_INST                                                      TIMA0
#define LOCK_PWM_INST_IRQHandler                                TIMA0_IRQHandler
#define LOCK_PWM_INST_INT_IRQN                                  (TIMA0_INT_IRQn)
#define LOCK_PWM_INST_CLK_FREQ                                          32000000
/* GPIO defines for channel 0 */
#define GPIO_LOCK_PWM_C0_PORT                                              GPIOA
#define GPIO_LOCK_PWM_C0_PIN                                       DL_GPIO_PIN_0
#define GPIO_LOCK_PWM_C0_IOMUX                                    (IOMUX_PINCM1)
#define GPIO_LOCK_PWM_C0_IOMUX_FUNC                   IOMUX_PINCM1_PF_TIMA0_CCP0
#define GPIO_LOCK_PWM_C0_IDX                                 DL_TIMER_CC_0_INDEX

/* Defines for LOCK2_PWM */
#define LOCK2_PWM_INST                                                     TIMG8
#define LOCK2_PWM_INST_IRQHandler                               TIMG8_IRQHandler
#define LOCK2_PWM_INST_INT_IRQN                                 (TIMG8_INT_IRQn)
#define LOCK2_PWM_INST_CLK_FREQ                                         32000000
/* GPIO defines for channel 0 */
#define GPIO_LOCK2_PWM_C0_PORT                                             GPIOA
#define GPIO_LOCK2_PWM_C0_PIN                                      DL_GPIO_PIN_3
#define GPIO_LOCK2_PWM_C0_IOMUX                                   (IOMUX_PINCM8)
#define GPIO_LOCK2_PWM_C0_IOMUX_FUNC                  IOMUX_PINCM8_PF_TIMG8_CCP0
#define GPIO_LOCK2_PWM_C0_IDX                                DL_TIMER_CC_0_INDEX

/* Defines for FAN_1_2_PWM */
#define FAN_1_2_PWM_INST                                                   TIMG6
#define FAN_1_2_PWM_INST_IRQHandler                             TIMG6_IRQHandler
#define FAN_1_2_PWM_INST_INT_IRQN                               (TIMG6_INT_IRQn)
#define FAN_1_2_PWM_INST_CLK_FREQ                                       32000000
/* GPIO defines for channel 0 */
#define GPIO_FAN_1_2_PWM_C0_PORT                                           GPIOB
#define GPIO_FAN_1_2_PWM_C0_PIN                                    DL_GPIO_PIN_2
#define GPIO_FAN_1_2_PWM_C0_IOMUX                                (IOMUX_PINCM15)
#define GPIO_FAN_1_2_PWM_C0_IOMUX_FUNC               IOMUX_PINCM15_PF_TIMG6_CCP0
#define GPIO_FAN_1_2_PWM_C0_IDX                              DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_FAN_1_2_PWM_C1_PORT                                           GPIOB
#define GPIO_FAN_1_2_PWM_C1_PIN                                   DL_GPIO_PIN_11
#define GPIO_FAN_1_2_PWM_C1_IOMUX                                (IOMUX_PINCM28)
#define GPIO_FAN_1_2_PWM_C1_IOMUX_FUNC               IOMUX_PINCM28_PF_TIMG6_CCP1
#define GPIO_FAN_1_2_PWM_C1_IDX                              DL_TIMER_CC_1_INDEX

/* Defines for FAN_3_4_PWM */
#define FAN_3_4_PWM_INST                                                   TIMG7
#define FAN_3_4_PWM_INST_IRQHandler                             TIMG7_IRQHandler
#define FAN_3_4_PWM_INST_INT_IRQN                               (TIMG7_INT_IRQn)
#define FAN_3_4_PWM_INST_CLK_FREQ                                       32000000
/* GPIO defines for channel 0 */
#define GPIO_FAN_3_4_PWM_C0_PORT                                           GPIOA
#define GPIO_FAN_3_4_PWM_C0_PIN                                   DL_GPIO_PIN_28
#define GPIO_FAN_3_4_PWM_C0_IOMUX                                 (IOMUX_PINCM3)
#define GPIO_FAN_3_4_PWM_C0_IOMUX_FUNC                IOMUX_PINCM3_PF_TIMG7_CCP0
#define GPIO_FAN_3_4_PWM_C0_IDX                              DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_FAN_3_4_PWM_C1_PORT                                           GPIOA
#define GPIO_FAN_3_4_PWM_C1_PIN                                    DL_GPIO_PIN_4
#define GPIO_FAN_3_4_PWM_C1_IOMUX                                 (IOMUX_PINCM9)
#define GPIO_FAN_3_4_PWM_C1_IOMUX_FUNC                IOMUX_PINCM9_PF_TIMG7_CCP1
#define GPIO_FAN_3_4_PWM_C1_IDX                              DL_TIMER_CC_1_INDEX



/* Defines for TIMER_0 */
#define TIMER_0_INST                                                     (TIMA1)
#define TIMER_0_INST_IRQHandler                                 TIMA1_IRQHandler
#define TIMER_0_INST_INT_IRQN                                   (TIMA1_INT_IRQn)
#define TIMER_0_INST_LOAD_VALUE                                             (0U)
#define TIMER_0_INST_PUB_0_CH                                               (15)



/* Defines for USART1 */
#define USART1_INST                                                        UART0
#define USART1_INST_FREQUENCY                                           32000000
#define USART1_INST_IRQHandler                                  UART0_IRQHandler
#define USART1_INST_INT_IRQN                                      UART0_INT_IRQn
#define GPIO_USART1_RX_PORT                                                GPIOA
#define GPIO_USART1_TX_PORT                                                GPIOA
#define GPIO_USART1_RX_PIN                                        DL_GPIO_PIN_11
#define GPIO_USART1_TX_PIN                                        DL_GPIO_PIN_10
#define GPIO_USART1_IOMUX_RX                                     (IOMUX_PINCM22)
#define GPIO_USART1_IOMUX_TX                                     (IOMUX_PINCM21)
#define GPIO_USART1_IOMUX_RX_FUNC                      IOMUX_PINCM22_PF_UART0_RX
#define GPIO_USART1_IOMUX_TX_FUNC                      IOMUX_PINCM21_PF_UART0_TX
#define USART1_BAUD_RATE                                                (115200)
#define USART1_IBRD_32_MHZ_115200_BAUD                                      (17)
#define USART1_FBRD_32_MHZ_115200_BAUD                                      (23)
/* Defines for UART_0 */
#define UART_0_INST                                                        UART1
#define UART_0_INST_FREQUENCY                                           32000000
#define UART_0_INST_IRQHandler                                  UART1_IRQHandler
#define UART_0_INST_INT_IRQN                                      UART1_INT_IRQn
#define GPIO_UART_0_RX_PORT                                                GPIOA
#define GPIO_UART_0_TX_PORT                                                GPIOA
#define GPIO_UART_0_RX_PIN                                        DL_GPIO_PIN_18
#define GPIO_UART_0_TX_PIN                                        DL_GPIO_PIN_17
#define GPIO_UART_0_IOMUX_RX                                     (IOMUX_PINCM40)
#define GPIO_UART_0_IOMUX_TX                                     (IOMUX_PINCM39)
#define GPIO_UART_0_IOMUX_RX_FUNC                      IOMUX_PINCM40_PF_UART1_RX
#define GPIO_UART_0_IOMUX_TX_FUNC                      IOMUX_PINCM39_PF_UART1_TX
#define UART_0_BAUD_RATE                                                  (9600)
#define UART_0_IBRD_32_MHZ_9600_BAUD                                       (208)
#define UART_0_FBRD_32_MHZ_9600_BAUD                                        (21)





/* Defines for ADC12_0 */
#define ADC12_0_INST                                                        ADC0
#define ADC12_0_INST_IRQHandler                                  ADC0_IRQHandler
#define ADC12_0_INST_INT_IRQN                                    (ADC0_INT_IRQn)
#define ADC12_0_ADCMEM_EVSE_CP_IN_ADC                         DL_ADC12_MEM_IDX_0
#define ADC12_0_ADCMEM_EVSE_CP_IN_ADC_REF       DL_ADC12_REFERENCE_VOLTAGE_INTREF
#define ADC12_0_ADCMEM_EVSE_CP_IN_ADC_REF_VOLTAGE_V                                    2.50
#define ADC12_0_ADCMEM_EVSE_CP_IN_ADC2                        DL_ADC12_MEM_IDX_1
#define ADC12_0_ADCMEM_EVSE_CP_IN_ADC2_REF       DL_ADC12_REFERENCE_VOLTAGE_INTREF
#define ADC12_0_ADCMEM_EVSE_CP_IN_ADC2_REF_VOLTAGE_V                                    2.50
#define ADC12_0_ADCMEM_C1_PP                                  DL_ADC12_MEM_IDX_2
#define ADC12_0_ADCMEM_C1_PP_REF                 DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_0_ADCMEM_C1_PP_REF_VOLTAGE_V                                     3.3
#define ADC12_0_ADCMEM_C2_PP                                  DL_ADC12_MEM_IDX_3
#define ADC12_0_ADCMEM_C2_PP_REF               DL_ADC12_REFERENCE_VOLTAGE_INTREF
#define ADC12_0_ADCMEM_C2_PP_REF_VOLTAGE_V                                    2.50
#define ADC12_0_INST_SUB_CH                                                 (15)
#define GPIO_ADC12_0_C0_PORT                                               GPIOA
#define GPIO_ADC12_0_C0_PIN                                       DL_GPIO_PIN_27
#define GPIO_ADC12_0_IOMUX_C0                                    (IOMUX_PINCM60)
#define GPIO_ADC12_0_IOMUX_C0_FUNC                (IOMUX_PINCM60_PF_UNCONNECTED)
#define GPIO_ADC12_0_C1_PORT                                               GPIOA
#define GPIO_ADC12_0_C1_PIN                                       DL_GPIO_PIN_26
#define GPIO_ADC12_0_IOMUX_C1                                    (IOMUX_PINCM59)
#define GPIO_ADC12_0_IOMUX_C1_FUNC                (IOMUX_PINCM59_PF_UNCONNECTED)
#define GPIO_ADC12_0_C2_PORT                                               GPIOA
#define GPIO_ADC12_0_C2_PIN                                       DL_GPIO_PIN_25
#define GPIO_ADC12_0_IOMUX_C2                                    (IOMUX_PINCM55)
#define GPIO_ADC12_0_IOMUX_C2_FUNC                (IOMUX_PINCM55_PF_UNCONNECTED)
#define GPIO_ADC12_0_C3_PORT                                               GPIOA
#define GPIO_ADC12_0_C3_PIN                                       DL_GPIO_PIN_24
#define GPIO_ADC12_0_IOMUX_C3                                    (IOMUX_PINCM54)
#define GPIO_ADC12_0_IOMUX_C3_FUNC                (IOMUX_PINCM54_PF_UNCONNECTED)

/* Defines for ADC12_1 */
#define ADC12_1_INST                                                        ADC1
#define ADC12_1_INST_IRQHandler                                  ADC1_IRQHandler
#define ADC12_1_INST_INT_IRQN                                    (ADC1_INT_IRQn)
#define ADC12_1_ADCMEM_PT1000_C1_N                            DL_ADC12_MEM_IDX_0
#define ADC12_1_ADCMEM_PT1000_C1_N_REF           DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_PT1000_C1_N_REF_VOLTAGE_V                                     3.3
#define ADC12_1_ADCMEM_Smoke_Sensor                           DL_ADC12_MEM_IDX_1
#define ADC12_1_ADCMEM_Smoke_Sensor_REF        DL_ADC12_REFERENCE_VOLTAGE_INTREF
#define ADC12_1_ADCMEM_Smoke_Sensor_REF_VOLTAGE_V                                    2.50
#define ADC12_1_ADCMEM_PT1000_C1_P                            DL_ADC12_MEM_IDX_2
#define ADC12_1_ADCMEM_PT1000_C1_P_REF           DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_PT1000_C1_P_REF_VOLTAGE_V                                     3.3
#define ADC12_1_ADCMEM_PT1000_C2_N                            DL_ADC12_MEM_IDX_3
#define ADC12_1_ADCMEM_PT1000_C2_N_REF           DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_PT1000_C2_N_REF_VOLTAGE_V                                     3.3
#define ADC12_1_ADCMEM_PT1000_C2_P                            DL_ADC12_MEM_IDX_4
#define ADC12_1_ADCMEM_PT1000_C2_P_REF           DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_PT1000_C2_P_REF_VOLTAGE_V                                     3.3
#define ADC12_1_ADCMEM_C1_PP                                  DL_ADC12_MEM_IDX_5
#define ADC12_1_ADCMEM_C1_PP_REF                 DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_C1_PP_REF_VOLTAGE_V                                     3.3
#define ADC12_1_ADCMEM_C2_PP                                  DL_ADC12_MEM_IDX_6
#define ADC12_1_ADCMEM_C2_PP_REF                 DL_ADC12_REFERENCE_VOLTAGE_VDDA
#define ADC12_1_ADCMEM_C2_PP_REF_VOLTAGE_V                                     3.3
#define GPIO_ADC12_1_C5_PORT                                               GPIOB
#define GPIO_ADC12_1_C5_PIN                                       DL_GPIO_PIN_18
#define GPIO_ADC12_1_IOMUX_C5                                    (IOMUX_PINCM44)
#define GPIO_ADC12_1_IOMUX_C5_FUNC                (IOMUX_PINCM44_PF_UNCONNECTED)
#define GPIO_ADC12_1_C0_PORT                                               GPIOA
#define GPIO_ADC12_1_C0_PIN                                       DL_GPIO_PIN_15
#define GPIO_ADC12_1_IOMUX_C0                                    (IOMUX_PINCM37)
#define GPIO_ADC12_1_IOMUX_C0_FUNC                (IOMUX_PINCM37_PF_UNCONNECTED)
#define GPIO_ADC12_1_C4_PORT                                               GPIOB
#define GPIO_ADC12_1_C4_PIN                                       DL_GPIO_PIN_17
#define GPIO_ADC12_1_IOMUX_C4                                    (IOMUX_PINCM43)
#define GPIO_ADC12_1_IOMUX_C4_FUNC                (IOMUX_PINCM43_PF_UNCONNECTED)
#define GPIO_ADC12_1_C8_PORT                                               GPIOA
#define GPIO_ADC12_1_C8_PIN                                       DL_GPIO_PIN_22
#define GPIO_ADC12_1_IOMUX_C8                                    (IOMUX_PINCM47)
#define GPIO_ADC12_1_IOMUX_C8_FUNC                (IOMUX_PINCM47_PF_UNCONNECTED)
#define GPIO_ADC12_1_C6_PORT                                               GPIOB
#define GPIO_ADC12_1_C6_PIN                                       DL_GPIO_PIN_19
#define GPIO_ADC12_1_IOMUX_C6                                    (IOMUX_PINCM45)
#define GPIO_ADC12_1_IOMUX_C6_FUNC                (IOMUX_PINCM45_PF_UNCONNECTED)


/* Defines for VREF */
#define VREF_VOLTAGE_MV                                                     2500
#define VREF_READY_DELAY                                                   (320)




/* Defines for DMA_CH0 */
#define DMA_CH0_CHAN_ID                                                      (0)
#define ADC12_0_INST_DMA_TRIGGER                      (DMA_ADC0_EVT_GEN_BD_TRIG)


/* Defines for FRAM_CS: GPIOB.13 with pinCMx 30 on package pin 1 */
#define GPIO_GRP_0_FRAM_CS_PORT                                          (GPIOB)
#define GPIO_GRP_0_FRAM_CS_PIN                                  (DL_GPIO_PIN_13)
#define GPIO_GRP_0_FRAM_CS_IOMUX                                 (IOMUX_PINCM30)
/* Defines for DISPLAY_RESET_LED3: GPIOB.16 with pinCMx 33 on package pin 4 */
#define GPIO_GRP_0_DISPLAY_RESET_LED3_PORT                               (GPIOB)
#define GPIO_GRP_0_DISPLAY_RESET_LED3_PIN                       (DL_GPIO_PIN_16)
#define GPIO_GRP_0_DISPLAY_RESET_LED3_IOMUX                      (IOMUX_PINCM33)
/* Defines for DISPLAY_CS_LED1: GPIOA.14 with pinCMx 36 on package pin 7 */
#define GPIO_GRP_0_DISPLAY_CS_LED1_PORT                                  (GPIOA)
#define GPIO_GRP_0_DISPLAY_CS_LED1_PIN                          (DL_GPIO_PIN_14)
#define GPIO_GRP_0_DISPLAY_CS_LED1_IOMUX                         (IOMUX_PINCM36)
/* Defines for DISPLAY_DC_LED2: GPIOA.16 with pinCMx 38 on package pin 9 */
#define GPIO_GRP_0_DISPLAY_DC_LED2_PORT                                  (GPIOA)
#define GPIO_GRP_0_DISPLAY_DC_LED2_PIN                          (DL_GPIO_PIN_16)
#define GPIO_GRP_0_DISPLAY_DC_LED2_IOMUX                         (IOMUX_PINCM38)
/* Defines for METER_CS: GPIOA.21 with pinCMx 46 on package pin 17 */
#define GPIO_GRP_0_METER_CS_PORT                                         (GPIOA)
#define GPIO_GRP_0_METER_CS_PIN                                 (DL_GPIO_PIN_21)
#define GPIO_GRP_0_METER_CS_IOMUX                                (IOMUX_PINCM46)
/* Defines for GPS_1PPS: GPIOB.20 with pinCMx 48 on package pin 19 */
#define GPIO_GRP_0_GPS_1PPS_PORT                                         (GPIOB)
#define GPIO_GRP_0_GPS_1PPS_PIN                                 (DL_GPIO_PIN_20)
#define GPIO_GRP_0_GPS_1PPS_IOMUX                                (IOMUX_PINCM48)
/* Defines for GPIO1: GPIOB.21 with pinCMx 49 on package pin 20 */
#define GPIO_GRP_0_GPIO1_PORT                                            (GPIOB)
#define GPIO_GRP_0_GPIO1_PIN                                    (DL_GPIO_PIN_21)
#define GPIO_GRP_0_GPIO1_IOMUX                                   (IOMUX_PINCM49)
/* Defines for LOCK_DIR: GPIOB.6 with pinCMx 23 on package pin 58 */
#define GPIO_GRP_0_LOCK_DIR_PORT                                         (GPIOB)
#define GPIO_GRP_0_LOCK_DIR_PIN                                  (DL_GPIO_PIN_6)
#define GPIO_GRP_0_LOCK_DIR_IOMUX                                (IOMUX_PINCM23)
/* Defines for LOCK_nSLEEP: GPIOA.12 with pinCMx 34 on package pin 5 */
#define GPIO_GRP_0_LOCK_nSLEEP_PORT                                      (GPIOA)
#define GPIO_GRP_0_LOCK_nSLEEP_PIN                              (DL_GPIO_PIN_12)
#define GPIO_GRP_0_LOCK_nSLEEP_IOMUX                             (IOMUX_PINCM34)
/* Defines for CP_ENABLE: GPIOB.22 with pinCMx 50 on package pin 21 */
#define GPIO_GRP_0_CP_ENABLE_PORT                                        (GPIOB)
#define GPIO_GRP_0_CP_ENABLE_PIN                                (DL_GPIO_PIN_22)
#define GPIO_GRP_0_CP_ENABLE_IOMUX                               (IOMUX_PINCM50)
/* Defines for MIRROR_L2L3: GPIOB.24 with pinCMx 52 on package pin 23 */
#define GPIO_GRP_0_MIRROR_L2L3_PORT                                      (GPIOB)
#define GPIO_GRP_0_MIRROR_L2L3_PIN                              (DL_GPIO_PIN_24)
#define GPIO_GRP_0_MIRROR_L2L3_IOMUX                             (IOMUX_PINCM52)
/* Defines for GPIO3: GPIOA.29 with pinCMx 4 on package pin 36 */
#define GPIO_GRP_0_GPIO3_PORT                                            (GPIOA)
#define GPIO_GRP_0_GPIO3_PIN                                    (DL_GPIO_PIN_29)
#define GPIO_GRP_0_GPIO3_IOMUX                                    (IOMUX_PINCM4)
/* Defines for GPIO4: GPIOA.30 with pinCMx 5 on package pin 37 */
#define GPIO_GRP_0_GPIO4_PORT                                            (GPIOA)
#define GPIO_GRP_0_GPIO4_PIN                                    (DL_GPIO_PIN_30)
#define GPIO_GRP_0_GPIO4_IOMUX                                    (IOMUX_PINCM5)
/* Defines for SLEEP: GPIOB.26 with pinCMx 57 on package pin 28 */
#define GPIO_GRP_0_SLEEP_PORT                                            (GPIOB)
#define GPIO_GRP_0_SLEEP_PIN                                    (DL_GPIO_PIN_26)
#define GPIO_GRP_0_SLEEP_IOMUX                                   (IOMUX_PINCM57)
/* Defines for PM_IRQ0: GPIOB.25 with pinCMx 56 on package pin 27 */
#define GPIO_GRP_0_PM_IRQ0_PORT                                          (GPIOB)
#define GPIO_GRP_0_PM_IRQ0_PIN                                  (DL_GPIO_PIN_25)
#define GPIO_GRP_0_PM_IRQ0_IOMUX                                 (IOMUX_PINCM56)
/* Defines for MIRROR_L1: GPIOB.0 with pinCMx 12 on package pin 47 */
#define GPIO_GRP_0_MIRROR_L1_PORT                                        (GPIOB)
#define GPIO_GRP_0_MIRROR_L1_PIN                                 (DL_GPIO_PIN_0)
#define GPIO_GRP_0_MIRROR_L1_IOMUX                               (IOMUX_PINCM12)
/* Defines for PM_IRQ1: GPIOA.2 with pinCMx 7 on package pin 42 */
#define GPIO_GRP_0_PM_IRQ1_PORT                                          (GPIOA)
#define GPIO_GRP_0_PM_IRQ1_PIN                                   (DL_GPIO_PIN_2)
#define GPIO_GRP_0_PM_IRQ1_IOMUX                                  (IOMUX_PINCM7)
/* Defines for LOCK_nFAULT: GPIOA.1 with pinCMx 2 on package pin 34 */
#define GPIO_GRP_0_LOCK_nFAULT_PORT                                      (GPIOA)
#define GPIO_GRP_0_LOCK_nFAULT_PIN                               (DL_GPIO_PIN_1)
#define GPIO_GRP_0_LOCK_nFAULT_IOMUX                              (IOMUX_PINCM2)
/* Defines for LOCK2_DIR: GPIOB.7 with pinCMx 24 on package pin 59 */
#define GPIO_GRP_0_LOCK2_DIR_PORT                                        (GPIOB)
#define GPIO_GRP_0_LOCK2_DIR_PIN                                 (DL_GPIO_PIN_7)
#define GPIO_GRP_0_LOCK2_DIR_IOMUX                               (IOMUX_PINCM24)
/* Defines for Coil_AC2: GPIOB.4 with pinCMx 17 on package pin 52 */
#define GPIO_GRP_0_Coil_AC2_PORT                                         (GPIOB)
#define GPIO_GRP_0_Coil_AC2_PIN                                  (DL_GPIO_PIN_4)
#define GPIO_GRP_0_Coil_AC2_IOMUX                                (IOMUX_PINCM17)
/* Defines for Coil_AC1: GPIOB.3 with pinCMx 16 on package pin 51 */
#define GPIO_GRP_0_Coil_AC1_PORT                                         (GPIOB)
#define GPIO_GRP_0_Coil_AC1_PIN                                  (DL_GPIO_PIN_3)
#define GPIO_GRP_0_Coil_AC1_IOMUX                                (IOMUX_PINCM16)
/* Defines for STATUS_LED: GPIOA.7 with pinCMx 14 on package pin 49 */
#define GPIO_GRP_0_STATUS_LED_PORT                                       (GPIOA)
#define GPIO_GRP_0_STATUS_LED_PIN                                (DL_GPIO_PIN_7)
#define GPIO_GRP_0_STATUS_LED_IOMUX                              (IOMUX_PINCM14)
/* Defines for Coil_DC1_1: GPIOB.14 with pinCMx 31 on package pin 2 */
#define GPIO_GRP_0_Coil_DC1_1_PORT                                       (GPIOB)
#define GPIO_GRP_0_Coil_DC1_1_PIN                               (DL_GPIO_PIN_14)
#define GPIO_GRP_0_Coil_DC1_1_IOMUX                              (IOMUX_PINCM31)
/* Defines for Coil_DC2_1: GPIOB.15 with pinCMx 32 on package pin 3 */
#define GPIO_GRP_0_Coil_DC2_1_PORT                                       (GPIOB)
#define GPIO_GRP_0_Coil_DC2_1_PIN                               (DL_GPIO_PIN_15)
#define GPIO_GRP_0_Coil_DC2_1_IOMUX                              (IOMUX_PINCM32)
/* Defines for Coil_Merger: GPIOB.23 with pinCMx 51 on package pin 22 */
#define GPIO_GRP_0_Coil_Merger_PORT                                      (GPIOB)
#define GPIO_GRP_0_Coil_Merger_PIN                              (DL_GPIO_PIN_23)
#define GPIO_GRP_0_Coil_Merger_IOMUX                             (IOMUX_PINCM51)
/* Defines for Coil_Pre: GPIOB.27 with pinCMx 58 on package pin 29 */
#define GPIO_GRP_0_Coil_Pre_PORT                                         (GPIOB)
#define GPIO_GRP_0_Coil_Pre_PIN                                 (DL_GPIO_PIN_27)
#define GPIO_GRP_0_Coil_Pre_IOMUX                                (IOMUX_PINCM58)


/* Defines for CRC */
#define CRC_SEED                                                           (0x0)




/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);
void SYSCFG_DL_CP3V3_init(void);
void SYSCFG_DL_LOCK_PWM_init(void);
void SYSCFG_DL_LOCK2_PWM_init(void);
void SYSCFG_DL_FAN_1_2_PWM_init(void);
void SYSCFG_DL_FAN_3_4_PWM_init(void);
void SYSCFG_DL_TIMER_0_init(void);
void SYSCFG_DL_USART1_init(void);
void SYSCFG_DL_UART_0_init(void);
void SYSCFG_DL_ADC12_0_init(void);
void SYSCFG_DL_ADC12_1_init(void);
void SYSCFG_DL_VREF_init(void);
void SYSCFG_DL_DMA_init(void);

void SYSCFG_DL_CRC_init(void);
void SYSCFG_DL_SYSTICK_init(void);

bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
