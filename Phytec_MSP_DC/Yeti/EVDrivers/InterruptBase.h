#ifndef SRC_EVDRIVERS_INTERRUPTBASE_H_
#define SRC_EVDRIVERS_INTERRUPTBASE_H_

// #include "baremetal_errno_stub.h"  // MUST be first

#include <list>
#include <cstdint>
#include "ti_msp_dl_config.h"

class InterruptBase {
public:
    enum class IntType {
        GPIO,
        TIMER,
        UART_RX,
        UART_TX,
        ADC,
        SPI_TX,
        SPI_RX
    };

    virtual void GPIO_InterruptCallback(uint32_t pin) {}
    virtual void TIMER_PeriodElapsedCallback(uint32_t timer) {}
    virtual void UART_RxCallback(uint32_t uart) {}
    virtual void UART_TxCallback(uint32_t uart) {}
    virtual void ADC_ConvCpltCallback(uint32_t adc) {}
    virtual void SPI_TxCallback(uint32_t spi) {}
    virtual void SPI_RxCallback(uint32_t spi) {}
    bool registerCallback(IntType type);
    bool removeCallback(IntType type);  
    
};

#endif
