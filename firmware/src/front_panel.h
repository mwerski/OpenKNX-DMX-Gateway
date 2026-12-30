#pragma once
#include <Arduino.h>

// Optionale Frontplatine: PCF8574 (LEDs, Taster) und OLED 64x32.
// Alle Funktionen sind ohne Frontplatine wirkungslos. Nur aus loop() aufrufen.
namespace FrontPanel {
// Werte entsprechen den Pins des PCF8574. LEDs und Taster sind low-aktiv.
enum Led : uint8_t { LED_ETH_LINK = 0, LED_ETH_RX = 1, LED_DMX_TX = 2, LED_LIGHTS = 3, LED_DMX_ACTIVE = 5 };
enum Key : uint8_t { KEY_NONE = 0xFF, KEY_LIGHTS_OFF = 4, KEY_DMX_TOGGLE = 6, KEY_RESET = 7 };

void begin();
void setLed(Led led, bool on);
void pulseLed(Led led);  // schaltet nach 20 ms wieder ab, nur LED_ETH_RX und LED_DMX_TX

// Liefert einen neu gedrueckten Taster. Bei dunklem Display weckt der erste
// Druck nur das Display.
Key pollKey();

void setIdleText(const char *line1, const char *line2);     // Daueranzeige
void showMessage(const char *line1, const char *line2);     // fuer 2,5 s
void update();                                              // zyklisch aufrufen
}  // namespace FrontPanel
