// Copyright (c) 2026 J Hudson
// See the LICENSE file for more information.



#include <tusb.h>
#include "pico/async_context_threadsafe_background.h"
#include "pico/util/queue.h"
#include "hardware/gpio.h"

#include "util.h"

#define USB_INTERFACE_NUMBER 0

//host = USB side of the connection
static queue_t* fromHost;
static queue_t* toHost;
static queue_t* lineChange;

async_context_threadsafe_background_t asyncContext;

// void usbLock(){
//     async_context_acquire_lock_blocking(&asyncContext.core);
// }

// void usbUnlock(){
//     async_context_release_lock(&asyncContext.core);
// }

//this is called when holding the async lock
void pushToUSB( unsigned usbInterfaceNumber ){
    if( tud_cdc_n_connected(usbInterfaceNumber)){
        bool keepLooping=true;
        while( keepLooping ){
            
            char buf[64];

            //this function is the only one that removes
            //data from toHost, so even if some other function
            //should preempt this one and add data to toHost,
            //the queue level will only get larger,
            //so count will still be valid.
            unsigned count = min( 
                tud_cdc_n_write_available(usbInterfaceNumber),
                min( 
                    queue_get_level(toHost),
                    sizeof(buf) 
                )
            );
            if( count == 0 )
                break;
            for(unsigned i=0;i<count;++i){
                //this should never fail since we 
                //verified the count above
                queue_try_remove(toHost,&buf[i]);
            }

            char* p = buf;
            while(count > 0 ){
                //we're holding the async lock, so this won't be preempted
                unsigned nw = tud_cdc_n_write(usbInterfaceNumber,p,count);
                if( nw == 0 ){
                    //usb was disconnected? Discard rest of data
                    keepLooping=false;
                    break;
                }
                p += nw;
                count -= nw;
            }
        }
        tud_cdc_n_write_flush(usbInterfaceNumber);
    }
}

//get as much data as we can from the interface,
//up to the capacity of the buffer. If disconnected, stop.
//This is called while holding the async lock
void pullFromUSB(unsigned usbInterfaceNumber){
    while(tud_cdc_n_connected(usbInterfaceNumber)){

        if( queue_is_full(fromHost))
            break;

        if( 0 == tud_cdc_n_available(usbInterfaceNumber) ){
            break;
        }
        uint8_t c;
        unsigned nr = tud_cdc_n_read(usbInterfaceNumber,&c,1);
        if( nr == 0 ){
            //error?
            break;
        }
        //this should never fail since we already verified the queue is not full
        queue_try_add(fromHost,&c);
    }
}

//task that is called every millisecond to handle usb events
//This is called from async context so we don't need to take the lock.
static void periodicTask(async_context_t* ctx, async_at_time_worker_t* w){

    tud_task();

    if( tud_cdc_n_connected(USB_INTERFACE_NUMBER) ){
        pullFromUSB(USB_INTERFACE_NUMBER);
        pushToUSB(USB_INTERFACE_NUMBER);
    } else {
        //should we clear the queue? Or buffer the data for later?
    }
    
    async_context_add_at_time_worker_in_ms(ctx,w,1);
}

//data received. This is called from within
//the tud_task callback, so we need not take the lock
void tud_cdc_rx_cb(uint8_t usbInterface){
    switch(usbInterface){
        case USB_INTERFACE_NUMBER:
            pullFromUSB(usbInterface);
            break;
    }
}

//dispatched by tud_task in async context so we need not take the lock.
//transmit to USB complete: If we have data buffered, try to push it out
//the USB interface
void tud_cdc_tx_complete_cb(uint8_t usbInterface){
    switch(usbInterface){
        case USB_INTERFACE_NUMBER:
            pushToUSB(usbInterface);
            break;
    }
}

//called by tud_task in async context when interface is ready
void tud_mount_cb(void){
}

//called by tud_task in async context when interface is not ready (unplugged)
void tud_umount_cb(void){
}
  
//called by tud_task when line parameters change
void tud_cdc_line_coding_cb( uint8_t usbInterface, cdc_line_coding_t const* conf ){
    if( usbInterface != USB_INTERFACE_NUMBER )
        return;
   
    struct SerialLineParameters params;
    params.baud = conf->bit_rate;

    switch(conf->stop_bits){
        case 0:
            //1 stop bit
            params.stop_bits = 1;
            break;
        case 1:
            //1.5 stop bits. Not supported on uart.
            //Ignore.
            return;
        case 2:
            //2 stop bits
            params.stop_bits = 2;
            break;
        default:
            return;
    }

    if( conf->data_bits < 5 || conf->data_bits > 8 ){
        //not supported
        return;
    } else {
        params.data_bits = conf->data_bits;
    }

    switch(conf->parity){
        case 0:
            params.parity = UART_PARITY_NONE; 
            break;
        case 1:
            params.parity = UART_PARITY_ODD;
            break;
        case 2:
            params.parity = UART_PARITY_EVEN;
            break;
        default:
            return; //mark and space parity not supported
    }

    queue_try_add( lineChange, &params );

}


//called by tud_task in async context when line state changes
//for now, we don't use these.
void tud_cdc_line_state_cb(uint8_t interface, bool dtr, bool rts){
}

void initUSB( queue_t* fromHost_, queue_t* toHost_, queue_t* lineChange_){
    fromHost=fromHost_;
    toHost = toHost_;
    lineChange = lineChange_;
     
    //rh = "root hub"
    tusb_rhport_init_t init = {
        .role = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_FULL
    };

    tusb_init(BOARD_TUD_RHPORT, &init);

      //set up periodic task to run and pull data as needed
    async_context_threadsafe_background_init_with_defaults(&asyncContext);

    static async_at_time_worker_t periodicWorker = {
        .do_work = periodicTask
    };
    async_context_add_at_time_worker_in_ms(&(asyncContext.core),&periodicWorker,1);

}