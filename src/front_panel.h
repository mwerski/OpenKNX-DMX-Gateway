#pragma once
#include <Arduino.h>

// Optionale Frontplatine: PCF8574 (LEDs, Taster) und OLED 64x32.
// Alle Funktionen sind ohne Frontplatine wirkungslos. Nur aus loop() aufrufen.
namespace FrontPanel {
// Die Belegung des PCF8574 steht in front_panel.cpp. Die Frontplatine v0.3 (Build-Flag
// FRONT_PANEL_V03) hat weniger LEDs, fehlende werden uebergangen. Dort zeigt LED_ETH_LINK
// auch den Empfang: Die leuchtende LED wird bei Netzwerkdaten kurz dunkel.
enum Led : uint8_t { LED_ETH_LINK, LED_ETH_RX, LED_DMX_TX, LED_LIGHTS, LED_DMX_ACTIVE, LED_PROG, LED_COUNT };
enum Key : uint8_t { KEY_NONE, KEY_LIGHTS_OFF, KEY_LIGHTS_TOGGLE, KEY_DMX_TOGGLE, KEY_PAGE, KEY_RESET, KEY_PROG };

void begin(char protocolSymbol);  // Symbol im Lebenszeichen des Displays
void setLed(Led led, bool on);
void pulseLed(Led led);  // schaltet nach 20 ms wieder ab, nur LED_ETH_RX und LED_DMX_TX

// Liefert einen neu gedrueckten Taster. Bei dunklem Display weckt der erste
// Druck nur das Display.
// Bisherige Frontplatinen, RESTART: kurz (beim Loslassen) = KEY_RESET, 2 s halten = KEY_PROG.
// Frontplatine v0.3, PROG: kurz (beim Loslassen) = KEY_PROG, 5 s halten = KEY_RESET.
Key pollKey();

void setProgMode(bool on);  // LED PROG leuchtet, ohne sie blinkt "DMX ACTIVE"; Display zeigt PROG

void setIdleText(const char *line1, const char *line2);     // Daueranzeige, beendet eine Seite
void setPage(const char *line1, const char *line2);         // ersetzt die Daueranzeige, bis das Display abschaltet
void clearPage();
bool pageActive();
void showMessage(const char *line1, const char *line2);     // fuer 2,5 s
void update();                                              // zyklisch aufrufen
}  // namespace FrontPanel
