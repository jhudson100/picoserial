# Copyright (c) 2026 J Hudson
# See the LICENSE file for more information.

cmake_minimum_required(VERSION 3.13)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(
    -I ${CMAKE_SOURCE_DIR}/clib
)

add_link_options(-nostdlib)

include(/usr/local/pico-sdk/pico_sdk_init.cmake)

project(picoserial)

#don't wrap malloc
#set(SKIP_PICO_MALLOC 1)

pico_sdk_init()

add_executable(picoserial
    main.c
    usb.c
    usb_descriptors.c
    clib/stdio.c
    clib/sys/cdefs.c
    clib/string.c
    clib/stdlib.c
    util.c
)


target_link_libraries( picoserial PRIVATE
    pico_platform
    pico_stdlib
    tinyusb_device
    pico_async_context_threadsafe_background
    hardware_irq
    pico_base
    pico_time
    pico_unique_id
)

#ensure tinyusb can find our config files
target_include_directories(
    picoserial
    PRIVATE ${CMAKE_CURRENT_LIST_DIR}
)

if( PICO_BOARD STREQUAL "pico" )
    message( STATUS  "Compile for Pico")

    target_compile_definitions(picoserial PRIVATE 
        IS_PICO=1
        IS_PICO_W=0
    )

    target_link_libraries( picoserial PRIVATE
        pico_status_led
    )

elseif( PICO_BOARD STREQUAL "pico_w" )

    message( STATUS  "Compile for Pico W")
    
    target_link_libraries(picoserial PRIVATE 
        pico_status_led
        pico_cyw43_arch_none
    )
    
    target_compile_definitions(picoserial PRIVATE 
        IS_PICO=0
        IS_PICO_W=1
    )
else()
    message(FATAL_ERROR "No PICO_BOARD symbol defined")
endif()

target_compile_options( picoserial PRIVATE
    -Wall
)

#1=enable serial over usb and picotool
pico_enable_stdio_usb(picoserial 0)

#1=enable serial over uart pins
pico_enable_stdio_uart(picoserial 0)

#this creates the map, bin, hex, and uf2 files
pico_add_extra_outputs(picoserial)
