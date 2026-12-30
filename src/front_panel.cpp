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
constexpr uint32_t LONG_PRESS_MS = 2000;
constexpr uint32_t PROG_BLINK_MS = 250;

U8X8_SSD1306_64X32_1F_HW_I2C oled(U8X8_PIN_NONE);

bool panelPresent = false;
bool oledPresent = false;

uint8_t port = 0xFF;  // Tasterpins muessen als Eingang auf 1 bleiben
uint8_t lastKeys = 0xFF;
uint32_t lastKeyPoll = 0;
uint32_t pulseStart[8] = {0};
bool pulseActive[8] = {false};

bool displayOn = true;
bool messageActive = false;
uint32_t messageStart = 0;
uint32_t lastActivity = 0;
uint32_t lastHeartbeat = 0;
uint8_t heartbeatPos = 0;
char idleText[2][9] = {"", ""};
char protocolSymbol = 'A';

bool resetHeld = false;
uint32_t resetSince = 0;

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

void writeLed(uint8_t led, bool on) { writePort(on ? port & ~(1 << led) : port | (1 << led)); }

void drawLines(const char *line1, const char *line2) {
  char buf[9];
  snprintf(buf, sizeof(buf), "%-8s", line1);
  oled.drawString(0, 1, buf);
  snprintf(buf, sizeof(buf), "%-8s", line2);
  oled.drawString(0, 2, buf);
}

void wakeDisplay() {
  displayOn = true;
  lastActivity = millis();
  if (!messageActive) drawLines(idleText[0], idleText[1]);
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
    if (progMode) return;  // blinkt gerade
  }
  writeLed(led, on);
}

void setProgMode(bool on) {
  progMode = on;
  if (on) {
    showMessage("KNX", "PROG on");
  } else {
    writeLed(LED_DMX_ACTIVE, dmxActiveLed);
    showMessage("KNX", "PROG off");
  }
}

void pulseLed(Led led) {
  if (!panelPresent) return;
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

  // RESTART: Entscheidung erst beim Loslassen oder nach 2 s
  if (resetHeld) {
    if (keys & (1 << KEY_RESET)) {
      resetHeld = false;
      return KEY_RESET;
    }
    if (millis() - resetSince >= LONG_PRESS_MS) {
      resetHeld = false;
      return KEY_PROG;
    }
  }

  for (Key key : {KEY_RESET, KEY_DMX_TOGGLE, KEY_LIGHTS_OFF}) {
    if (!(pressed & (1 << key))) continue;
    if (oledPresent && !displayOn) {
      wakeDisplay();
      return KEY_NONE;
    }
    lastActivity = millis();
    if (key == KEY_RESET) {
      resetHeld = true;
      resetSince = millis();
      return KEY_NONE;
    }
    return key;
  }
  return KEY_NONE;
}

void setIdleText(const char *line1, const char *line2) {
  strlcpy(idleText[0], line1, sizeof(idleText[0]));
  strlcpy(idleText[1], line2, sizeof(idleText[1]));
  if (oledPresent) wakeDisplay();
}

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

  if (progMode && now - lastProgBlink >= PROG_BLINK_MS) {
    lastProgBlink = now;
    writeLed(LED_DMX_ACTIVE, port & (1 << LED_DMX_ACTIVE));
  }

  if (!oledPresent || !displayOn) return;

  if (messageActive) {
    if (now - messageStart < MESSAGE_MS) return;
    messageActive = false;
    drawLines(idleText[0], idleText[1]);
  }
  if (now - lastActivity >= DISPLAY_OFF_MS) {
    displayOn = false;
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
