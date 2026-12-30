// Art-Net/sACN -> DMX Gateway, Seeed XIAO ESP32-S3 auf Hauptplatine v0.2
// WLAN und Bluetooth werden nicht gestartet: Der 5-V-Regler liefert nur 500 mA.

#include <Arduino.h>
#include <ETH.h>
#include <NetworkUdp.h>

#include <LXArtNet.h>
#include <LXSACN.h>

#include "dmx_output.h"
#include "front_panel.h"
#include "pins.h"

namespace {
constexpr uint32_t DHCP_TIMEOUT_MS = 10000;
const IPAddress FALLBACK_IP(192, 168, 5, 1);
const IPAddress FALLBACK_MASK(255, 255, 255, 0);
const IPAddress SACN_MULTICAST(239, 255, 0, 1);  // Universum 1

NetworkUDP udp;
LXDMXEthernet *receiver = nullptr;

IPAddress activeIP;
bool linkUp = false;
bool fallbackUsed = false;
uint32_t linkUpSince = 0;

bool dmxActive = true;
bool lightsOn = false;

void setLightsOn(bool on) {
  lightsOn = on;
  FrontPanel::setLed(FrontPanel::LED_LIGHTS, on);
}

void startReceiver() {
  udp.stop();
#if USE_SACN
  if (!receiver) receiver = new LXSACN();
  udp.beginMulticast(SACN_MULTICAST, receiver->dmxPort());
#else
  if (!receiver) {
    receiver = new LXArtNet(activeIP, ETH.subnetMask());
  } else {
    static_cast<LXArtNet *>(receiver)->setLocalIP(activeIP, ETH.subnetMask());
  }
  udp.begin(receiver->dmxPort());
  static_cast<LXArtNet *>(receiver)->send_art_poll_reply(&udp);
#endif
}

void updateNetwork() {
  const bool up = ETH.linkUp();
  if (up != linkUp) {
    linkUp = up;
    linkUpSince = millis();
    FrontPanel::setLed(FrontPanel::LED_ETH_LINK, up);
    Serial.println(up ? "Ethernet: Link aktiv" : "Ethernet: kein Link");
    if (!up) {
      activeIP = IPAddress();
      FrontPanel::setIdleText("Network", "no link");
    } else {
      FrontPanel::setIdleText("Network", "DHCP");
    }
  }
  if (!linkUp) return;

  const IPAddress ip = ETH.localIP();
  if (ip == IPAddress()) {
    if (!fallbackUsed && millis() - linkUpSince >= DHCP_TIMEOUT_MS) {
      Serial.println("Keine DHCP-Adresse erhalten, verwende Fallback-IP");
      fallbackUsed = true;
      ETH.config(FALLBACK_IP, IPAddress(), FALLBACK_MASK);
    }
    return;
  }
  if (ip == activeIP) return;

  activeIP = ip;
  Serial.printf("IP-Adresse: %s\n", ip.toString().c_str());
  char line1[9], line2[9];
  snprintf(line1, sizeof(line1), "%u.%u.", ip[0], ip[1]);
  snprintf(line2, sizeof(line2), "%u.%u", ip[2], ip[3]);
  FrontPanel::setIdleText(line1, line2);
  startReceiver();
}

void handleKeys() {
  switch (FrontPanel::pollKey()) {
    case FrontPanel::KEY_RESET:
      Serial.println("Neustart...");
      FrontPanel::showMessage("Reset...", "");
      delay(500);
      ESP.restart();
      break;
    case FrontPanel::KEY_DMX_TOGGLE:
      // Bei inaktivem DMX bleiben die zuletzt empfangenen Werte stehen.
      dmxActive = !dmxActive;
      FrontPanel::setLed(FrontPanel::LED_DMX_ACTIVE, dmxActive);
      FrontPanel::showMessage("DMX Mode", dmxActive ? "ACTIVE" : "INACTIVE");
      Serial.println(dmxActive ? "DMX aktiviert" : "DMX deaktiviert");
      break;
    case FrontPanel::KEY_LIGHTS_OFF:
      DmxOutput::clear();
      setLightsOn(false);
      FrontPanel::showMessage("Lights", "OFF");
      Serial.println("Alle Kanaele auf 0");
      break;
    default:
      break;
  }
}

// Liefert true, solange Pakete anliegen.
bool receive() {
  if (!receiver || activeIP == IPAddress()) return false;
  if (receiver->readDMXPacket(&udp) != RESULT_DMX_RECEIVED) return false;

  FrontPanel::pulseLed(FrontPanel::LED_ETH_RX);
  if (!dmxActive) return true;

  uint8_t values[DmxOutput::SLOTS];
  const int count = constrain(receiver->numberOfSlots(), 0, (int)DmxOutput::SLOTS);
  bool anyOn = false;
  for (int i = 0; i < count; i++) {
    values[i] = receiver->getSlot(i + 1);
    anyOn |= values[i] != 0;
  }
  DmxOutput::setSlots(values, count);
  if (anyOn != lightsOn) setLightsOn(anyOn);
  FrontPanel::pulseLed(FrontPanel::LED_DMX_TX);
  return true;
}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // ohne USB-Host nicht blockieren
  Serial.println("\nArt-Net/sACN DMX Gateway (XIAO ESP32-S3)");

  if (!DmxOutput::begin(PIN_DMX_TX, PIN_DMX_DIR)) Serial.println("FEHLER: DMX-Ausgabe nicht gestartet");

  FrontPanel::begin();
  FrontPanel::setLed(FrontPanel::LED_DMX_ACTIVE, dmxActive);
  FrontPanel::setIdleText("Network", "no link");
  FrontPanel::showMessage("Net-Mode", USE_SACN ? "sACN" : "Art-Net");

  // IRQ und RST sind auf der Platine nicht verbunden: Der Treiber pollt (10 ms).
  if (!ETH.begin(ETH_PHY_W5500, 1, PIN_ETH_CS, -1, -1, SPI2_HOST, PIN_ETH_SCK, PIN_ETH_MISO, PIN_ETH_MOSI)) {
    Serial.println("FEHLER: W5500 nicht gefunden, Neustart in 5 s");
    FrontPanel::showMessage("Network", "ERROR");
    delay(5000);
    ESP.restart();
  }
  Serial.printf("MAC-Adresse: %s\n", ETH.macAddress().c_str());
}

void loop() {
  updateNetwork();
  handleKeys();
  const bool busy = receive();
  FrontPanel::update();
  if (!busy) delay(1);
}
