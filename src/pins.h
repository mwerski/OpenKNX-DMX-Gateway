#pragma once
#include <Arduino.h>

// Belegung der Hauptplatine v0.2 (XIAO-Sockel U8)
// J3 Pin 5: bei den bisherigen Frontplatinen INT des PCF8574 (ungenutzt, die Taster werden
// abgefragt), bei der Frontplatine v0.3 Datenleitung der WS2812 (Build-Flag FRONT_PANEL_V03)
constexpr uint8_t PIN_STATUS_LEDS = D1;
constexpr uint8_t PIN_DMX_DIR = D2;    // DE/RE des RS-485-Treibers, HIGH = senden
constexpr uint8_t PIN_ETH_CS = D3;
constexpr uint8_t PIN_SDA = D4;
constexpr uint8_t PIN_SCL = D5;
constexpr uint8_t PIN_DMX_TX = D6;
constexpr uint8_t PIN_ETH_SCK = D8;
constexpr uint8_t PIN_ETH_MISO = D9;
constexpr uint8_t PIN_ETH_MOSI = D10;
// INT und RST des W5500 sind nicht mit dem Modul verbunden.
