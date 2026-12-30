// Copyright (c) 2026 J Hudson
// See the LICENSE file for more information.


#include "pico/util/queue.h"
#include "usb.h"
#include "hardware/uart.h"
#include "util.h"
#include "hardware/gpio.h"

//we have 256KB of RAM on a Pico,
//so we might as well use a lot of it.
//queue_t has max size of 64K elements (uint16_t is
//used for count/capacity)
#define MAX_QUEUE_SIZE 16384

#define SERIAL_UART_GPIO_TMIT 0
#define SERIAL_UART_GPIO_RECV 1
#define DEFAULT_BIT_RATE 115200
 

//host = system connected with USB
static queue_t fromHost;
static queue_t toHost;
static queue_t lineChange;

static uart_inst_t* uart = uart0;

void pullDataFromUart(){
    while( uart_is_readable(uart)){
        ledPulse();
        uint8_t c;
        //we verified  the uart is readable, so this should not block
        uart_read_blocking(uart, &c, 1);
        if(!queue_try_add(&toHost, &c))
            break;
    }
}
    
void pushDataToUart(){
    //send as much data out the uart as we can, stopping if the uart can't accept more data
    //or the ring buffer is empty
    while( uart_is_writable(uart) ){
        uint8_t c;
        if(!queue_try_remove(&fromHost, &c ))
            break;
        uart_write_blocking(uart, &c, 1 );
    }
}

void initUART(){
    //must set gpio function first to avoid losing data
    gpio_set_function(SERIAL_UART_GPIO_TMIT, GPIO_FUNC_UART);
    gpio_set_function(SERIAL_UART_GPIO_RECV, GPIO_FUNC_UART);
    
    //After GPIO is set up, initialize uart
    uart_init(uart, DEFAULT_BIT_RATE );
}

int main(){

    queue_init(&fromHost,1,MAX_QUEUE_SIZE);
    queue_init(&toHost,1,MAX_QUEUE_SIZE);
    queue_init(&lineChange,sizeof(struct SerialLineParameters),32);

    ledInit();
    initUART();
    initUSB(&fromHost, &toHost, &lineChange);

    //usb data is handled via async task and callbacks
    while(1){
        pullDataFromUart();
        pushDataToUart();
        ledTask();
    }
    
    return 0;   //bogus
}
