/*
 * Gpio.h - MSPM0 version
 */

#ifndef GPIO_MSPM0_H_
#define GPIO_MSPM0_H_

#include <stdint.h>
#include "ti_msp_dl_config.h"

class Gpio {
public:
    Gpio(GPIO_Regs *port, uint32_t pin);
    virtual ~Gpio();

    void set();
    void reset();
    bool read();

    uint32_t getPinMask();
    GPIO_Regs *getPort();


    GPIO_Regs* getPort() const { return port; }
    uint32_t getPin() const { return pin; }
    uint32_t getPinMask() const { return (1U << pin); }
    

private:
    GPIO_Regs *port;
    uint32_t pin;
};

#endif // GPIO_MSPM0_H_