#include "status_leds.h"

#ifdef FRONT_PANEL_V03

#include <Arduino.h>

namespace {
constexpr uint32_t REFRESH_MS = 1000;
constexpr uint32_t TICK_HZ = 20000000;  // 50 ns
constexpr int BITS = StatusLeds::COUNT * 24;
static_assert(BITS <= RMT_SYMBOLS_PER_CHANNEL_BLOCK, "Daten passen nicht in einen RMT-Block");

int ledPin = -1;
uint8_t maxLevel = 0;  // Helligkeitsgrenze aus der ETS
uint8_t levels[StatusLeds::COUNT][3] = {{0}};
rmt_data_t symbols[BITS];  // muss bis zum Ende der Uebertragung gueltig bleiben
bool changed = true;
uint32_t lastSend = 0;

// Auch schwaches Licht bleibt sichtbar: nur 0 ergibt 0 (oder eine Grenze von 0 %)
uint8_t limit(uint8_t value) { return (value * maxLevel + 254) / 255; }
}  // namespace

namespace StatusLeds {

void begin(uint8_t pin, uint8_t maxPercent) {
  maxLevel = (maxPercent < 100 ? maxPercent : 100) * 255 / 100;
  if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, TICK_HZ)) {
    Serial.println("Status-LEDs: RMT nicht verfuegbar");
    return;
  }
  ledPin = pin;
}

void set(int led, const uint8_t rgb[3]) {
  if (led < 0 || led >= COUNT) return;
  for (int i = 0; i < 3; i++) {
    const uint8_t level = limit(rgb[i]);
    changed |= level != levels[led][i];
    levels[led][i] = level;
  }
}

void update() {
  if (ledPin < 0 || (!changed && millis() - lastSend < REFRESH_MS)) return;
  if (!rmtTransmitCompleted(ledPin)) return;

  static const uint8_t WIRE_ORDER[3] = {1, 0, 2};  // G, R, B, hoechstes Bit zuerst
  int n = 0;
  for (const auto &led : levels)
    for (uint8_t component : WIRE_ORDER)
      for (int bit = 7; bit >= 0; bit--) {
        const bool one = led[component] & (1 << bit);
        rmt_data_t &symbol = symbols[n++];
        symbol.level0 = 1;
        symbol.duration0 = one ? 14 : 7;  // 700 / 350 ns
        symbol.level1 = 0;
        symbol.duration1 = one ? 12 : 18;  // 600 / 900 ns
      }
  // Die Pause bis zum naechsten Aufruf (20 ms) uebernimmt die Daten in die LEDs
  if (!rmtWriteAsync(ledPin, symbols, BITS)) return;
  changed = false;
  lastSend = millis();
}

}  // namespace StatusLeds

#else

namespace StatusLeds {
void begin(uint8_t, uint8_t) {}
void set(int, const uint8_t[3]) {}
void update() {}
}  // namespace StatusLeds

#endif
