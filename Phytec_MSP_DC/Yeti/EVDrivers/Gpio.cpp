/*
 * Gpio.cpp - MSPM0 version
 */

// #include "baremetal_errno_stub.h"  // MUST be first
#include "../EVTasks/MainTask.h"

#include <vector>
#include <functional>
#include <iostream>

#include "Gpio.h"

#include "MgmtLink.h"

#define UART_DBG(fmt, ...) \
    do { MgmtLink* _ml = MgmtLink::getInstance(); \
         if (_ml) _ml->uart_debug_send(fmt, ##__VA_ARGS__); } while (0)
         
Gpio::Gpio(GPIO_Regs *p, uint32_t pinNumber)
    : port(p), pin(pinNumber) {
        printf("GPIO Constructor: port=%p, pin=%u   ", (void*)port, pin);
    }


Gpio::~Gpio() {}

void Gpio::set() {
    // DL_GPIO_setPins(port, 1U << pin);
        DL_GPIO_setPins(port, pin);

}

void Gpio::reset() {
    DL_GPIO_clearPins(port, pin);
}

bool Gpio::read() {
    UART_DBG("Before DL_GPIO_readPins\n");
    uint8_t ret;
    ret = (DL_GPIO_readPins(port, pin) != 0);
    UART_DBG("Before DL_GPIO_readPins 1\n");
    return ret;
    // return (DL_GPIO_readPins(port, pin) != 0);
}

uint32_t Gpio::getPinMask() {
    return pin;
}

GPIO_Regs *Gpio::getPort() {
    return port;
}