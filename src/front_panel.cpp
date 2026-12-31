#include "front_panel.h"

#include <U8x8lib.h>
#include <Wire.h>

#include "pins.h"

namespace {
constexpr uint8_t ADDR_PCF8574 = 0x20;
constexpr uint8_t ADDR_OLED = 0x3C;
constexpr uint32_t KEY_POLL_MS = 20;
constexpr uint32_t PULSE_MS = 20;
constexpr uint32_t MESSAGE_MS = 2500;
constexpr uint32_t HEARTBEAT_MS = 1000;
constexpr uint32_t DISPLAY_OFF_MS = 30000;
constexpr uint32_t PROG_BLINK_MS = 250;

// Pins des PCF8574 in der Reihenfolge von FrontPanel::Led. LEDs und Taster sind low-aktiv.
constexpr uint8_t NO_PIN = 0xFF;
struct KeyPin {
  uint8_t pin;
  FrontPanel::Key key;
};
#ifdef FRONT_PANEL_V03
constexpr uint8_t LED_PINS[] = {0, NO_PIN, NO_PIN, NO_PIN, 1, 2};
constexpr KeyPin KEY_PINS[] = {{4, FrontPanel::KEY_LIGHTS_TOGGLE}, {5, FrontPanel::KEY_PAGE}};
constexpr uint8_t HOLD_KEY_PIN = 6;
constexpr FrontPanel::Key SHORT_KEY = FrontPanel::KEY_PROG;
constexpr FrontPanel::Key LONG_KEY = FrontPanel::KEY_RESET;
constexpr uint32_t LONG_PRESS_MS = 5000;
#else
constexpr uint8_t LED_PINS[] = {0, 1, 2, 3, 5, NO_PIN};
constexpr KeyPin KEY_PINS[] = {{6, FrontPanel::KEY_DMX_TOGGLE}, {4, FrontPanel::KEY_LIGHTS_OFF}};
constexpr uint8_t HOLD_KEY_PIN = 7;
constexpr FrontPanel::Key SHORT_KEY = FrontPanel::KEY_RESET;
constexpr FrontPanel::Key LONG_KEY = FrontPanel::KEY_PROG;
constexpr uint32_t LONG_PRESS_MS = 2000;
#endif
static_assert(sizeof(LED_PINS) == FrontPanel::LED_COUNT, "Belegung passt nicht zu FrontPanel::Led");

// Ohne eigene Empfangs-LED: kurze Dunkelphase der Link-LED, auch bei Dauerempfang erkennbar
constexpr uint32_t RX_DARK_MS = 50;
constexpr uint32_t RX_PERIOD_MS = 250;

U8X8_SSD1306_64X32_1F_HW_I2C oled(U8X8_PIN_NONE);

bool panelPresent = false;
bool oledPresent = false;

uint8_t port = 0xFF;  // Tasterpins muessen als Eingang auf 1 bleiben
uint8_t lastKeys = 0xFF;
uint32_t lastKeyPoll = 0;
uint32_t pulseStart[FrontPanel::LED_COUNT] = {0};
bool pulseActive[FrontPanel::LED_COUNT] = {false};
bool linkLed = false;
bool rxDark = false;
uint32_t rxDarkStart = 0;

bool displayOn = true;
bool messageActive = false;
uint32_t messageStart = 0;
uint32_t lastActivity = 0;
uint32_t lastHeartbeat = 0;
uint8_t heartbeatPos = 0;
char idleText[2][9] = {"", ""};
char pageText[2][9] = {"", ""};
bool pageShown = false;
char protocolSymbol = 'A';

bool keyHeld = false;
uint32_t keyHeldSince = 0;

bool dmxActiveLed = false;
bool progMode = false;
uint32_t lastProgBlink = 0;

bool devicePresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void writePort(uint8_t value) {
  if (!panelPresent || value == port) return;
  port = value;
  Wire.beginTransmission(ADDR_PCF8574);
  Wire.write(port);
  Wire.endTransmission();
}

void writeLed(FrontPanel::Led led, bool on) {
  const uint8_t pin = LED_PINS[led];
  if (pin == NO_PIN) return;
  writePort(on ? port & ~(1 << pin) : port | (1 << pin));
}

void drawLines(const char *line1, const char *line2) {
  char buf[9];
  snprintf(buf, sizeof(buf), "%-8s", line1);
  oled.drawString(0, 1, buf);
  snprintf(buf, sizeof(buf), "%-8s", line2);
  oled.drawString(0, 2, buf);
}

void drawCurrent() {
  if (pageShown)
    drawLines(pageText[0], pageText[1]);
  else
    drawLines(idleText[0], idleText[1]);
}

void wakeDisplay() {
  displayOn = true;
  lastActivity = millis();
  if (!messageActive) drawCurrent();
}
}  // namespace

namespace FrontPanel {

void begin(char symbol) {
  protocolSymbol = symbol;
  Wire.begin(PIN_SDA, PIN_SCL);
  panelPresent = devicePresent(ADDR_PCF8574);
  oledPresent = panelPresent && devicePresent(ADDR_OLED);
  Serial.printf("Frontplatine: %s, Display: %s\n", panelPresent ? "ja" : "nein", oledPresent ? "ja" : "nein");

  if (panelPresent) {
    port = 0x00;  // erzwingt den ersten Schreibzugriff
    writePort(0xFF);
  }
  if (oledPresent) {
    oled.begin();
    oled.setPowerSave(0);
    oled.setFont(u8x8_font_chroma48medium8_r);
  }
  lastActivity = millis();
}

void setLed(Led led, bool on) {
  if (led == LED_DMX_ACTIVE) {
    dmxActiveLed = on;
    if (progMode && LED_PINS[LED_PROG] == NO_PIN) return;  // blinkt gerade
  }
  if (led == LED_ETH_LINK) {
    linkLed = on;
    rxDark = false;
  }
  writeLed(led, on);
}

void setProgMode(bool on) {
  progMode = on;
  writeLed(LED_PROG, on);
  if (on) {
    showMessage("KNX", "PROG on");
  } else {
    writeLed(LED_DMX_ACTIVE, dmxActiveLed);
    showMessage("KNX", "PROG off");
  }
}

void pulseLed(Led led) {
  if (!panelPresent) return;
  if (LED_PINS[led] == NO_PIN) {
    if (led != LED_ETH_RX || !linkLed || millis() - rxDarkStart < RX_PERIOD_MS) return;
    rxDark = true;
    rxDarkStart = millis();
    writeLed(LED_ETH_LINK, false);
    return;
  }
  setLed(led, true);
  pulseStart[led] = millis();
  pulseActive[led] = true;
}

Key pollKey() {
  if (!panelPresent || millis() - lastKeyPoll < KEY_POLL_MS) return KEY_NONE;
  lastKeyPoll = millis();

  if (Wire.requestFrom(ADDR_PCF8574, (uint8_t)1) != 1) return KEY_NONE;
  const uint8_t keys = Wire.read();
  const uint8_t pressed = lastKeys & ~keys;
  lastKeys = keys;

  // Taster mit zwei Funktionen: Entscheidung erst beim Loslassen oder nach LONG_PRESS_MS
  if (keyHeld) {
    if (keys & (1 << HOLD_KEY_PIN)) {
      keyHeld = false;
      return SHORT_KEY;
    }
    if (millis() - keyHeldSince >= LONG_PRESS_MS) {
      keyHeld = false;
      return LONG_KEY;
    }
  }

  uint8_t used = 1 << HOLD_KEY_PIN;
  for (const KeyPin &entry : KEY_PINS) used |= 1 << entry.pin;
  if (!(pressed & used)) return KEY_NONE;
  if (oledPresent && !displayOn) {
    wakeDisplay();
    return KEY_NONE;
  }
  lastActivity = millis();
  if (pressed & (1 << HOLD_KEY_PIN)) {
    keyHeld = true;
    keyHeldSince = millis();
    return KEY_NONE;
  }
  for (const KeyPin &entry : KEY_PINS)
    if (pressed & (1 << entry.pin)) return entry.key;
  return KEY_NONE;
}

void setIdleText(const char *line1, const char *line2) {
  strlcpy(idleText[0], line1, sizeof(idleText[0]));
  strlcpy(idleText[1], line2, sizeof(idleText[1]));
  pageShown = false;
  if (oledPresent) wakeDisplay();
}

void setPage(const char *line1, const char *line2) {
  if (!oledPresent) return;
  strlcpy(pageText[0], line1, sizeof(pageText[0]));
  strlcpy(pageText[1], line2, sizeof(pageText[1]));
  pageShown = true;
  messageActive = false;
  wakeDisplay();
}

void clearPage() {
  if (!oledPresent) return;
  pageShown = false;
  messageActive = false;
  wakeDisplay();
}

bool pageActive() { return pageShown; }

void showMessage(const char *line1, const char *line2) {
  if (!oledPresent) return;
  displayOn = true;
  lastActivity = messageStart = millis();
  messageActive = true;
  drawLines(line1, line2);
}

void update() {
  const uint32_t now = millis();

  for (Led led : {LED_ETH_RX, LED_DMX_TX}) {
    if (pulseActive[led] && now - pulseStart[led] >= PULSE_MS) {
      pulseActive[led] = false;
      setLed(led, false);
    }
  }

  if (rxDark && now - rxDarkStart >= RX_DARK_MS) {
    rxDark = false;
    writeLed(LED_ETH_LINK, linkLed);
  }

  if (progMode && LED_PINS[LED_PROG] == NO_PIN && now - lastProgBlink >= PROG_BLINK_MS) {
    lastProgBlink = now;
    writeLed(LED_DMX_ACTIVE, port & (1 << LED_PINS[LED_DMX_ACTIVE]));
  }

  if (!oledPresent || !displayOn) return;

  if (messageActive) {
    if (now - messageStart < MESSAGE_MS) return;
    messageActive = false;
    drawCurrent();
  }
  if (now - lastActivity >= DISPLAY_OFF_MS) {
    displayOn = false;
    pageShown = false;
    oled.clear();
    return;
  }
  if (now - lastHeartbeat >= HEARTBEAT_MS) {
    lastHeartbeat = now;
    const char symbols[] = {'/', '-', '\\', '|', protocolSymbol};
    oled.drawGlyph(7, 2, symbols[heartbeatPos]);
    heartbeatPos = (heartbeatPos + 1) % sizeof(symbols);
  }
}

}  // namespace FrontPanel
