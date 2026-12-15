// #include "baremetal_errno_stub.h"  // MUST be first

#include <vector>
#include <functional>
#include <iostream>

#include "InterruptBase.h"
#include "../EVTasks/MainTask.h"

// callback lists
static std::list<InterruptBase *> list_GPIO;
static std::list<InterruptBase *> list_TIMER;
static std::list<InterruptBase *> list_UART_RX;
static std::list<InterruptBase *> list_UART_TX;
static std::list<InterruptBase *> list_ADC;
static std::list<InterruptBase *> list_SPI_TX;
static std::list<InterruptBase *> list_SPI_RX;

// bool InterruptBase::registerCallback(IntType type)
// {
//     switch (type)
//     {
//         case IntType::GPIO:     list_GPIO.push_back(this); return true;
//         case IntType::TIMER:    list_TIMER.push_back(this); return true;
//         case IntType::UART_RX:  list_UART_RX.push_back(this); return true;
//         case IntType::UART_TX:  list_UART_TX.push_back(this); return true;
//         case IntType::ADC:      list_ADC.push_back(this); return true;
//         case IntType::SPI_TX:   list_SPI_TX.push_back(this); return true;
//         case IntType::SPI_RX:   list_SPI_RX.push_back(this); return true;
//     }
//     return false;
// }

// bool InterruptBase::removeCallback(IntType type)
// {
//     switch (type)
//     {
//         case IntType::GPIO:     list_GPIO.remove(this); return true;
//         case IntType::TIMER:    list_TIMER.remove(this); return true;
//         case IntType::UART_RX:  list_UART_RX.remove(this); return true;
//         case IntType::UART_TX:  list_UART_TX.remove(this); return true;
//         case IntType::ADC:      list_ADC.remove(this); return true;
//         case IntType::SPI_TX:   list_SPI_TX.remove(this); return true;
//         case IntType::SPI_RX:   list_SPI_RX.remove(this); return true;
//     }
//     return false;
// }
