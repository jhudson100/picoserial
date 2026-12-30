// Copyright (c) 2026 J Hudson
// See the LICENSE file for more information.


#include "util.h"
#include <stdio.h>
#include "stdarg.h"
#include "pico/stdlib.h"
#include "pico/time.h"

#if IS_PICO == 1
    #include "pico/status_led.h"        //pico only
#elif IS_PICO_W == 1
    #include "pico/cyw43_arch.h"
    #include "pico/status_led.h"        //pico only
#else
#endif

static bool debugOutputEnabled=false;

 

static bool ledState_;
static absolute_time_t ledOffTime=0;

static void ledState(bool on){
    #if IS_PICO_W == 1
        status_led_set_state(on);
    #elif IS_PICO == 1
        status_led_set_state(on);
    #endif
    ledState_ = on;
    
}
 

void ledInit(){
    #if IS_PICO_W == 1
        cyw43_arch_init();
        status_led_init_with_context(cyw43_arch_async_context());
    #else
        status_led_init();
    #endif
    ledState(false);
}

void ledPulse(){
    if(!ledState_)
        ledState(true);
    ledOffTime = delayed_by_ms( get_absolute_time(), 50 );
}

void ledTask(){
    if( ledState_ ){
        if( get_absolute_time() > ledOffTime ){
            ledState(false);
        }
    }
}

void dbgprintf(const char* fmt, ...){
    va_list vl;
    va_start(vl,fmt);
    vfprintf(stderr,fmt,vl);
    va_end(vl);
}
 
 