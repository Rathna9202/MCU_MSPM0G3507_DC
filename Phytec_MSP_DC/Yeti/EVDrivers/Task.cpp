/*
 * Task.cpp - MSPM0 FreeRTOS version
 */
//  #include "baremetal_errno_stub.h"  // MUST be first

// #include <vector>
// #include <functional>
// #include <iostream>
#include <cstdio>
#include "Task.h"
#include "../EVTasks/MainTask.h"

Task::Task(const char *name, uint32_t stackSize, UBaseType_t priority)
    : taskHandle(nullptr),
      taskName(name),
      stackSizeInWords(stackSize),
      prio(priority),
      isSuspended(false)
{
}

Task::~Task()
{
    // if (taskHandle != nullptr) {
    //     vTaskDelete(taskHandle);
    // }
}

void Task::run()
{
    DEBUG_PRINT("Task Run...\n");
    DEBUG_PRINT("RUN in task: %s\n", pcTaskGetName(NULL));
    BaseType_t result = xTaskCreate(
        Task::startTask,       // Task entry point
        taskName,
        stackSizeInWords,      // Stack size in words
        this,                  // Parameter to task
        prio,                  // Priority
        &taskHandle            // Task handle
    );
    DEBUG_PRINT("Free heap before create %s: %u\n",
       taskName,
       xPortGetFreeHeapSize());
    DEBUG_PRINT("Scheduler state: %d\n", xTaskGetSchedulerState());
    if (result != pdPASS) {
        DEBUG_PRINT("xTaskCreate FAILED for %s (err=%ld)\n", taskName, result);
        // Optional: trigger a safe system halt or assertion
        // configASSERT(0);
        } else {
            DEBUG_PRINT("Task %s created successfully\n", taskName);  // ← correct message
        }
    // xTaskResumeAll();  
}

void Task::runInCurrent()
{
    DEBUG_PRINT("Main Calls\n");
    main();  // Direct call
}

// void Task::suspend()
// {
//     if (taskHandle && !isSuspended) {
//         vTaskSuspend(taskHandle);
//         isSuspended = true;
//     }
// }

void Task::resume()
{
    if (taskHandle && isSuspended) {
        vTaskResume(taskHandle);
        isSuspended = false;
    }
}

void Task::startTask(void *argument)
{
    DEBUG_PRINT("START in task: %s\n", pcTaskGetName(NULL));
    Task *t = static_cast<Task *>(argument);
    DEBUG_PRINT("Starttask\n");
    if (t != nullptr) {
            DEBUG_PRINT("Starttask 1\n");
        t->main();  // Run user task code
    }
    DEBUG_PRINT("Starttask 2\n");
    vTaskDelete(nullptr);  // Auto-delete when finished
}
