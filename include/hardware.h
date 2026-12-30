#pragma once
// Hardwaredefinition: Seeed XIAO ESP32-S3 auf DMX-Hauptplatine v0.2
// Der W5500 wird ueber die ETH_PHY_*-Definitionen in platformio.ini eingebunden,
// die Anwendungspins stehen in firmware/src/pins.h.
#include "HardwareConfig.h"

#define DEVICE_ID "DMXGW1"
#define DEVICE_NAME "DMX Gateway"

#ifndef KNX_IP_LAN
    #define KNX_IP_LAN
#endif

// LED und BOOT-Taster auf dem XIAO. Bei geschlossenem Gehaeuse schaltet ein langer
// Druck auf RESTART (Frontplatine) den Programmiermodus um.
#define PROG_LED_PIN 21
#define PROG_LED_PIN_ACTIVE_ON LOW
#define PROG_BUTTON_PIN 0
#define PROG_BUTTON_PIN_INTERRUPT_ON FALLING
