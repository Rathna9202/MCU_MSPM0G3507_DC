/* Standard includes */
#include <stdio.h>

/* FreeRTOS */
#include <FreeRTOS.h>
#include <task.h>

/* TI DriverLib */
#include "ti_msp_dl_config.h"
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/dl_wwdt.h>

/* Main task header */
#include "Yeti/EVTasks/MainTask.h"

// #include "Yeti/EVDrivers/MgmtLink.h"

// #define UART_DBG(fmt, ...) \
//     do { MgmtLink* _ml = MgmtLink::getInstance(); \
//          if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)


/* ==========================================================================
 * TASK STACK / PRIORITY CONFIGURATION
 * ==========================================================================*/
#define MAIN_TASK_STACK_SIZE     256
#define MAIN_TASK_PRIORITY       2

/* ==========================================================================
 * WWDT CONFIGURATION (unchanged - 8.39 s timeout)
 * ==========================================================================*/
#define WWDT_CLK_DIVIDE          DL_WWDT_CLOCK_DIVIDE_8
#define WWDT_TIMER_PERIOD        DL_WWDT_TIMER_PERIOD_25_BITS
#define WWDT_WINDOW_OPEN         DL_WWDT_WINDOW_PERIOD_50
#define WWDT_SLEEP_MODE          DL_WWDT_STOP_IN_SLEEP

#define WATCHDOG_FEED_MS         5000

/* Forward declarations */
static void prvSetupHardware(void);
static void prvInitWWDT(void);

/* ==========================================================================
 *                                    MAIN
 * ==========================================================================*/
int main(void)
{
    printf("\n========================================\n");
    printf("[MAIN] Starting application - MSP0G3507\n");
    printf("========================================\n");
    
    prvSetupHardware();
    printf("[MAIN] Hardware setup completed\n");

    /* Create only the Main application task */
    printf("[MAIN] Creating MainTask...\n");
    if (xTaskCreate(StartMainTask, "MainTask",
                    MAIN_TASK_STACK_SIZE, NULL,
                    MAIN_TASK_PRIORITY, NULL) != pdPASS)
    {
        /* Task creation failed - blink LED rapidly and feed watchdog to prevent reset */
        printf("[MAIN] ERROR: Failed to create MainTask!\n");
        while (1) {
            DL_GPIO_setPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
            for(volatile int i=0; i<50000; i++);
            DL_GPIO_clearPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
            for(volatile int i=0; i<50000; i++);
            DL_WWDT_restart(WWDT0);  /* Keep feeding watchdog to show we're stuck in init, not crashed */
        }
    }

    printf("[MAIN] MainTask created successfully\n");
    printf("[MAIN] Starting FreeRTOS scheduler...\n");
    vTaskStartScheduler();

    /* Should never reach here - if it does, blink LED and feed watchdog */
    printf("[MAIN] ERROR: Scheduler returned - should never happen!\n");
    while (1) {
        DL_GPIO_setPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
        for(volatile int i=0; i<100000; i++);
        DL_GPIO_clearPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
        for(volatile int i=0; i<100000; i++);
        DL_WWDT_restart(WWDT0);  /* Keep feeding watchdog */
    }
}

/* ==========================================================================
 *                        HARDWARE INITIALISATION
 * ==========================================================================*/
static void prvSetupHardware(void)
{
    SYSCFG_DL_init();
    prvInitWWDT();
}

/* ==========================================================================
 *                         WWDT INITIALISATION
 * ==========================================================================*/
static void prvInitWWDT(void)
{
    DL_WWDT_initWatchdogMode(WWDT0,
                             WWDT_CLK_DIVIDE,
                             WWDT_TIMER_PERIOD,
                             WWDT_SLEEP_MODE,
                             WWDT_WINDOW_OPEN,
                             DL_WWDT_WINDOW_PERIOD_0);

    DL_WWDT_setActiveWindow(WWDT0, DL_WWDT_WINDOW0);
    DL_WWDT_restart(WWDT0);

    printf("[WWDT] Watchdog started: ~8.39 s timeout, feed every %d ms (via IdleHook)\n",
           WATCHDOG_FEED_MS);
}

/* ==========================================================================
 *                     FREE RTOS IDLE HOOK (RECOMMENDED)
 *
 * This is the BEST way to feed a window watchdog in FreeRTOS.
 *
 * - The Idle task runs only when NO application task is ready.
 * - If any task (MainTask, ControlPilot, PowerSwitch, etc.) enters a tight
 *   loop / deadlock / infinite wait when the coil closes → IdleHook stops
 *   running → watchdog is NOT fed → reset after ~8.39 s.
 * - We still respect the window: we only feed every ~2000 ms.
 * ==========================================================================*/
void vApplicationIdleHook(void)
{
    static TickType_t lastFeedTick = 0;
    TickType_t now = xTaskGetTickCount();

    /* Feed only every WATCHDOG_FEED_MS so we stay in the open window */
    if ((now - lastFeedTick) >= pdMS_TO_TICKS(WATCHDOG_FEED_MS))
    {
        DL_WWDT_restart(WWDT0);
        lastFeedTick = now;
    }
}
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    taskDISABLE_INTERRUPTS();
    
    /* Print error message if possible */
    printf("STACK OVERFLOW: Task %s\n", pcTaskName);
    
    /* Blink LED rapidly to indicate stack overflow, feed watchdog to prevent reset loop */
    while (1) {
        DL_GPIO_setPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
        for(volatile int i=0; i<100000; i++);
        DL_GPIO_clearPins(GPIO_GRP_0_GPIO1_PORT, GPIO_GRP_0_GPIO1_PIN);
        for(volatile int i=0; i<100000; i++);
        DL_WWDT_restart(WWDT0);  /* Feed watchdog to keep system alive for debugging */
    }
}
