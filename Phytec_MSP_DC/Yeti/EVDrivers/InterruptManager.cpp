// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>

#include "InterruptBase.h"
#include "../EVTasks/MainTask.h"

#define MAX_INTERRUPT_CLIENTS 10

static InterruptBase* gpioClients[MAX_INTERRUPT_CLIENTS];
static size_t gpioCount = 0;

static InterruptBase* timerClients[MAX_INTERRUPT_CLIENTS];
static size_t timerCount = 0;

static InterruptBase* uartRxClients[MAX_INTERRUPT_CLIENTS];
static size_t uartRxCount = 0;

static InterruptBase* uartTxClients[MAX_INTERRUPT_CLIENTS];
static size_t uartTxCount = 0;

static InterruptBase* adcClients[MAX_INTERRUPT_CLIENTS];
static size_t adcCount = 0;

static InterruptBase* spiTxClients[MAX_INTERRUPT_CLIENTS];
static size_t spiTxCount = 0;

static InterruptBase* spiRxClients[MAX_INTERRUPT_CLIENTS];
static size_t spiRxCount = 0;

static bool addClient(InterruptBase** arr, size_t* count, InterruptBase* obj)
{
    if (*count >= MAX_INTERRUPT_CLIENTS) return false;
    arr[*count] = obj;
    (*count)++;
    return true;
}

static bool removeClient(InterruptBase** arr, size_t* count, InterruptBase* obj)
{
    for (size_t i = 0; i < *count; i++) {
        if (arr[i] == obj) {
            arr[i] = arr[*count - 1];
            (*count)--;
            return true;
        }
    }
    return false;
}

bool InterruptBase::registerCallback(IntType type)
{
    switch (type) {
        case IntType::GPIO:     return addClient(gpioClients, &gpioCount, this);
        case IntType::TIMER:    return addClient(timerClients, &timerCount, this);
        case IntType::UART_RX:  return addClient(uartRxClients, &uartRxCount, this);
        case IntType::UART_TX:  return addClient(uartTxClients, &uartTxCount, this);
        case IntType::ADC:      return addClient(adcClients, &adcCount, this);
        case IntType::SPI_TX:   return addClient(spiTxClients, &spiTxCount, this);
        case IntType::SPI_RX:   return addClient(spiRxClients, &spiRxCount, this);
    }
    return false;
}

bool InterruptBase::removeCallback(IntType type)
{
    switch (type) {
        case IntType::GPIO:     return removeClient(gpioClients, &gpioCount, this);
        case IntType::TIMER:    return removeClient(timerClients, &timerCount, this);
        case IntType::UART_RX:  return removeClient(uartRxClients, &uartRxCount, this);
        case IntType::UART_TX:  return removeClient(uartTxClients, &uartTxCount, this);
        case IntType::ADC:      return removeClient(adcClients, &adcCount, this);
        case IntType::SPI_TX:   return removeClient(spiTxClients, &spiTxCount, this);
        case IntType::SPI_RX:   return removeClient(spiRxClients, &spiRxCount, this);
    }
    return false;
}
