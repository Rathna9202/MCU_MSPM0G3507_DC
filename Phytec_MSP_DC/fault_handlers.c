/*
 * fault_handlers.c - Custom fault handlers for debugging
 */

#include <stdint.h>
#include <stdio.h>
#include "ti_msp_dl_config.h"

/* Bound on the UART "wait for FIFO space" spins below. Without this,
 * a HardFault that happens while UART0's TX FIFO is stuck full (e.g.
 * as a fallout of the corruption that caused the fault in the first
 * place) makes this handler spin forever on the `while (*msg)` print
 * loop. Interrupts are already disabled at this point (cpsid i), so a
 * watchdog that only resets via an ISR/NMI can never fire either —
 * the result is a silent, permanent hang with no "HARD FAULT" message
 * ever printed and no reset. This timeout guarantees we fall through
 * to the explicit software reset below no matter what state UART0 is in. */
#define FAULT_UART_TX_TIMEOUT   100000u

static void fault_uart_print(const char *msg)
{
    while (*msg) {
        uint32_t timeout = FAULT_UART_TX_TIMEOUT;
        while (DL_UART_isTXFIFOFull(UART0)) {
            if (--timeout == 0) {
                /* Give up on printing — UART is stuck. Fall through to
                 * reset instead of spinning here forever. */
                return;
            }
        }
        DL_UART_transmitData(UART0, *msg++);
    }
}

/* Force a clean MCU reset. This does NOT depend on the watchdog, so it
 * still works even though interrupts are disabled and even if WWDT0 is
 * configured to reset only via an interrupt/NMI path. */
static void fault_force_reset(void)
{
    __DSB();
    NVIC_SystemReset();
    /* Never reached */
    while (1) {
        __NOP();
    }
}

/* Hard Fault Handler with diagnostic output */
void HardFault_Handler(void)
{
    /* Disable interrupts to prevent further issues */
    __asm volatile ("cpsid i");

    /* Capture fault registers (Cortex-M0+ has limited fault info) */
    volatile uint32_t *msp;
    volatile uint32_t stacked_r0;
    volatile uint32_t stacked_r1;
    volatile uint32_t stacked_r2;
    volatile uint32_t stacked_r3;
    volatile uint32_t stacked_r12;
    volatile uint32_t stacked_lr;
    volatile uint32_t stacked_pc;
    volatile uint32_t stacked_psr;
    
    __asm volatile (
        "MRS %0, MSP\n"
        : "=r" (msp)
    );
    
    stacked_r0  = msp[0];
    stacked_r1  = msp[1];
    stacked_r2  = msp[2];
    stacked_r3  = msp[3];
    stacked_r12 = msp[4];
    stacked_lr  = msp[5];
    stacked_pc  = msp[6];
    stacked_psr = msp[7];

    /* Try to output diagnostic info via UART0 (polling mode, bounded) */
    // fault_uart_print("\r\n╔════════════════════════════════════════════════════════════════╗\r\n");
    // fault_uart_print(  "║                    ⚠️  HARD FAULT DETECTED ⚠️                   ║\r\n");
    // fault_uart_print(  "╠════════════════════════════════════════════════════════════════╣\r\n");
    // fault_uart_print(  "║ Cause:   Memory access violation / illegal instruction       ║\r\n");
    // fault_uart_print(  "║ Action:  Forcing system reset in 1 second...                 ║\r\n");
    // fault_uart_print(  "╚════════════════════════════════════════════════════════════════╝\r\n");
    
    // printf("\r\n");
    // printf("╔════════════════════════════════════════════════════════════════╗\r\n");
    // printf("║                    ⚠️  HARD FAULT DETECTED ⚠️                   ║\r\n");
    // printf("╠════════════════════════════════════════════════════════════════╣\r\n");
    // printf("║ FAULT LOCATION:                                               ║\r\n");
    // printf("║  PC (Program Counter):    0x%08X                         ║\r\n", (unsigned int)stacked_pc);
    // printf("║  LR (Link Register):      0x%08X                         ║\r\n", (unsigned int)stacked_lr);
    // printf("║  PSR (Program Status):    0x%08X                         ║\r\n", (unsigned int)stacked_psr);
    // printf("╠════════════════════════════════════════════════════════════════╣\r\n");
    // printf("║ REGISTER DUMP:                                                ║\r\n");
    // printf("║  R0:  0x%08X   R1:  0x%08X                         ║\r\n", (unsigned int)stacked_r0, (unsigned int)stacked_r1);
    // printf("║  R2:  0x%08X   R3:  0x%08X                         ║\r\n", (unsigned int)stacked_r2, (unsigned int)stacked_r3);
    // printf("║  R12: 0x%08X   MSP: 0x%08X                         ║\r\n", (unsigned int)stacked_r12, (unsigned int)msp);
    // printf("╠════════════════════════════════════════════════════════════════╣\r\n");
    // printf("║ Possible causes:                                              ║\r\n");
    // printf("║  1. NULL pointer dereference (check R0-R3)                    ║\r\n");
    // printf("║  2. Stack overflow (MSP outside valid range)                  ║\r\n");
    // printf("║  3. Unaligned memory access (address not 4-byte aligned)      ║\r\n");
    // printf("║  4. Invalid function pointer (LR/PC points to invalid addr)   ║\r\n");
    // printf("║  5. Peripheral access before clock enable                     ║\r\n");
    // printf("╠════════════════════════════════════════════════════════════════╣\r\n");
    // printf("║ DIAGNOSIS:                                                    ║\r\n");
    
    /* Analyze PC to identify problem area */
    if (stacked_pc < 0x10000) {
        // printf("║  ⚠️  PC is in invalid memory region (< 0x10000)            ║\r\n");
        // printf("║  → Likely jumped to NULL or corrupted function pointer     ║\r\n");
    } else if (stacked_pc >= 0x20000000 && stacked_pc < 0x20010000) {
        // printf("║  ⚠️  PC is in RAM region (should be in FLASH)              ║\r\n");
        // printf("║  → Executing data as code or stack corruption              ║\r\n");
    } else if ((stacked_pc & 0x1) == 0) {
        // printf("║  ⚠️  PC has even address (should be odd for Thumb mode)    ║\r\n");
        // printf("║  → Invalid function pointer or corrupted return address    ║\r\n");
    }
    
    /* Check for NULL pointer access */
    if (stacked_r0 == 0 || stacked_r1 == 0 || stacked_r2 == 0 || stacked_r3 == 0) {
        // printf("║  ⚠️  One or more registers contain NULL (0x00000000)       ║\r\n");
        // printf("║  → Likely NULL pointer dereference                         ║\r\n");
    }
    
    /* Check stack pointer validity */
    if ((uint32_t)msp < 0x20000000 || (uint32_t)msp >= 0x20010000) {
        // printf("║  ⚠️  Stack pointer (MSP) outside valid RAM range           ║\r\n");
        // printf("║  → Stack corruption or overflow                            ║\r\n");
    }
    
    // printf("╚════════════════════════════════════════════════════════════════╝\r\n");
    // printf("\r\n");
    // printf("💡 LOOKUP PC ADDRESS: Use 'arm-none-eabi-addr2line -e Phytec_MSP_DC.out 0x%08X'\r\n", (unsigned int)stacked_pc);
    // printf("   to find the exact line of code that caused the fault.\r\n\r\n");

    /* Do not rely solely on the watchdog to recover the system — force
     * a software reset directly so a stuck UART or a watchdog that
     * needs interrupts can't turn this into a permanent hang. */
    fault_force_reset();
}

/* NMI Handler */
void NMI_Handler(void)
{
    __asm volatile ("cpsid i");

    // fault_uart_print("\r\n╔════════════════════════════════════════════════════════════════╗\r\n");
    // fault_uart_print(  "║                      ⚠️  NMI TRIGGERED ⚠️                      ║\r\n");
    // fault_uart_print(  "╠════════════════════════════════════════════════════════════════╣\r\n");
    // fault_uart_print(  "║ Cause:   Non-Maskable Interrupt (Clock failure or hardware)  ║\r\n");
    // fault_uart_print(  "║ Action:  Forcing system reset...                             ║\r\n");
    // fault_uart_print(  "╚════════════════════════════════════════════════════════════════╝\r\n");
    
    // printf("\r\n!!! NMI TRIGGERED - System reset in progress !!!\r\n");
    fault_force_reset();
}