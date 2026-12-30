// Copyright (c) 2026 J Hudson
// See the LICENSE file for more information.


#pragma once

#include <stdint.h>
#include "hardware/uart.h"

struct SerialLineParameters{
    uint32_t baud;
    uint32_t stop_bits; //1 or 2
    uint32_t data_bits; //5,6,7,8
    uart_parity_t parity;  
};

static inline unsigned min(unsigned a , unsigned b){
    return (a<b) ? a:b;
}

void ledInit();
void ledPulse();
void ledTask();

void fatal(const char* msg);
void dbgprintf(const char* fmt, ...);
