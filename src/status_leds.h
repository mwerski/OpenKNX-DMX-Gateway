#pragma once
#include <cstdint>

// Zwei WS2812 auf der Frontplatine (Datenleitung ueber J3 Pin 5). Nur mit dem Build-Flag
// FRONT_PANEL_V03 aktiv: Auf den bisherigen Frontplatinen haengt dort der INT-Ausgang des PCF8574,
// gegen den der ESP32 sonst treiben wuerde. Nur aus loop() aufrufen.
namespace StatusLeds {
constexpr int COUNT = 2;

void begin(uint8_t pin, uint8_t maxPercent);  // 0 % laesst die LEDs aus
void set(int led, const uint8_t rgb[3]);  // volle Farbe, die Helligkeit wird hier begrenzt
void update();                            // sendet Aenderungen und frischt jede Sekunde auf
}  // namespace StatusLeds
