/*
 * Task.h - MSPM0 FreeRTOS version
 */

#ifndef SRC_EVDRIVERS_TASK_H_
#define SRC_EVDRIVERS_TASK_H_

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#define STACK_BYTES(x) ((x) / sizeof(StackType_t))


class Task {
public:
    Task(const char *name, uint32_t stackSize,
         UBaseType_t priority = (tskIDLE_PRIORITY + 1));
    virtual ~Task();

    // Start as a new FreeRTOS task
    void run();

    // Run main() in current thread (blocking)
    void runInCurrent();

    // Suspend task
    void suspend();

    // Resume task
    void resume();
    void RemoteControlRxTask(void *arg);
    void ControlPilotTask(void *arg);


private:
    TaskHandle_t taskHandle;   // FreeRTOS task handle
    static void startTask(void *argument);
    virtual void main() = 0;

    const char *taskName;
    uint32_t stackSizeInWords;
    UBaseType_t prio;
    volatile bool isSuspended;
};

#endif // SRC_EVDRIVERS_TASK_H_
