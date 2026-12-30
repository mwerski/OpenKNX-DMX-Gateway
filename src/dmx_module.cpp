#include "dmx_module.h"

#include <ETH.h>
#include <LXArtNet.h>
#include <LXSACN.h>
#include <NetworkModule.h>

#include "front_panel.h"

DmxModule openknxDmxModule;

namespace {
constexpr uint32_t TICK_MS = 20;
constexpr uint32_t FALLBACK_AFTER_MS = 30000;
constexpr uint32_t ETH_MISSING_RESTART_MS = 30000;
constexpr int MAX_PACKETS_PER_LOOP = 4;
}  // namespace

// ---------------------------------------------------------------- DmxChannel

void DmxChannel::begin(uint8_t index) { _channelIndex = index; }

void DmxChannel::setup(bool configured) {
  _enabled = configured && ParamDMX_ChEnabled;
  if (!_enabled) return;

  RgbLight::Config config;
  config.start = ParamDMX_ChStart;
  config.order = ParamDMX_ChOrder;
  config.fadeMs = ParamDMX_ChFade;
  config.dimSeconds = ParamDMX_ChDimTime;
  config.onFull = ParamDMX_ChOnMode;
  light.configure(config);

  // Statusobjekte sofort lesbar machen, ohne beim Start zu senden
  KoDMX_ChSwitchState.valueNoSend(false, DPT_Switch);
  KoDMX_ChBrightnessState.valueNoSend((uint8_t)0, DPT_Scaling);
  KoDMX_ChColorState.valueNoSend((uint32_t)0, DPT_Colour_RGB);
}

void DmxChannel::processInputKo(GroupObject &ko) {
  if (!_enabled) return;
  switch (DMX_KoCalcIndex(ko.asap())) {
    case DMX_KoChSwitch:
      light.switchTo(ko.value(DPT_Switch));
      break;
    case DMX_KoChDim: {
      // DPT 3.007: Bit 3 Richtung (1 = heller), Bits 2-0 Schrittweite (0 = Stopp)
      const uint8_t raw = ko.valueRef()[0];
      light.dim(raw & 0x08, raw & 0x07);
      break;
    }
    case DMX_KoChBrightness:
      light.setBrightness(ko.valueRef()[0]);  // Rohwert 0..255 entspricht 0..100 %
      break;
    case DMX_KoChColor: {
      const uint8_t *rgb = ko.valueRef();
      light.setColor(rgb[0], rgb[1], rgb[2]);
      break;
    }
  }
}

void DmxChannel::sendChangedState() {
  if (!_enabled || light.dimming()) return;

  if (light.on() != _sentOn) {
    _sentOn = light.on();
    KoDMX_ChSwitchState.value(_sentOn, DPT_Switch);
  }
  if (light.brightness() != _sentBrightness) {
    _sentBrightness = light.brightness();
    GroupObject &ko = KoDMX_ChBrightnessState;
    ko.valueRef()[0] = _sentBrightness;
    ko.objectWritten();
  }
  uint8_t rgb[3];
  light.color(rgb);
  if (memcmp(rgb, _sentColor, sizeof(rgb)) != 0) {
    memcpy(_sentColor, rgb, sizeof(rgb));
    GroupObject &ko = KoDMX_ChColorState;
    memcpy(ko.valueRef(), rgb, sizeof(rgb));
    ko.objectWritten();
  }
}

// ----------------------------------------------------------------- DmxModule

void DmxModule::setup(bool configured) {
  if (configured) {
    _sacn = ParamDMX_Protocol == 1;
    _universe = ParamDMX_Universe;
    _netTimeoutMs = ParamDMX_NetTimeout * 1000UL;
  }
  if (_sacn && _universe == 0) _universe = 1;  // sACN zaehlt ab 1

  for (uint8_t i = 0; i < DMX_ChannelCount; i++) {
    _channels[i].begin(i);
    _channels[i].setup(configured);
  }

  FrontPanel::begin(_sacn ? 'S' : 'A');
  FrontPanel::setLed(FrontPanel::LED_DMX_ACTIVE, _active);
  FrontPanel::setIdleText("Network", "no link");
  FrontPanel::showMessage("Net-Mode", _sacn ? "sACN" : "Art-Net");

  if (configured) {
    KoDMX_ActiveState.valueNoSend(_active, DPT_Switch);
    KoDMX_LightsState.valueNoSend(false, DPT_Switch);
    KoDMX_NetState.valueNoSend(false, DPT_State);
    KoDMX_Fault.valueNoSend(_fault, DPT_Alarm);
  }
}

void DmxModule::processAfterStartupDelay() {
  if (!knx.configured()) return;
  KoDMX_ActiveState.objectWritten();
  KoDMX_Fault.objectWritten();
}

void DmxModule::loop(bool configured) {
  updateNetwork(configured);
  receive();
  handleKeys();
  if (millis() - _lastTick >= TICK_MS) updateLights();
  FrontPanel::update();
}

void DmxModule::sendState(GroupObject &ko, bool value, const Dpt &dpt) {
  if (knx.configured()) ko.value(value, dpt);
}

void DmxModule::processInputKo(GroupObject &ko) {
  switch (ko.asap()) {
    case DMX_KoActive:
      setActive(ko.value(DPT_Switch));
      return;
    case DMX_KoAllOff:
      allOff();
      return;
  }
  const int channel = DMX_KoCalcChannel(ko.asap());
  if (channel >= 0) _channels[channel].processInputKo(ko);
}

// Das Netzwerk selbst verwaltet OFM-Network, hier wird nur auf Aenderungen reagiert.
void DmxModule::updateNetwork(bool configured) {
  if (!ETH.handle()) {
    if (_ethMissingSince == 0) {
      _ethMissingSince = max<uint32_t>(millis(), 1);
      logErrorP("W5500 nicht gefunden");
      FrontPanel::setIdleText("Network", "ERROR");
    } else if (millis() - _ethMissingSince >= ETH_MISSING_RESTART_MS) {
      openknx.restart();
    }
    return;
  }

  const bool up = openknxNetwork.connected();
  if (up != _linkUp) {
    _linkUp = up;
    _linkUpSince = millis();
    FrontPanel::setLed(FrontPanel::LED_ETH_LINK, up);
    if (!up) _activeIP = IPAddress();
    FrontPanel::setIdleText("Network", up ? "DHCP" : "no link");
  }
  if (!_linkUp) return;

  const IPAddress ip = openknxNetwork.localIP();
  if (ip == IPAddress()) {
    // Nur ohne ETS-Konfiguration: Im KNX-Betrieb wuerde eine Fallback-Adresse nach einem
    // Stromausfall haften bleiben, wenn der Router langsamer startet als das Gateway.
    if (!configured && !_fallbackUsed && millis() - _linkUpSince >= FALLBACK_AFTER_MS) {
      _fallbackUsed = true;
      logInfoP("Keine DHCP-Adresse, verwende 192.168.5.1");
      ETH.config(IPAddress(192, 168, 5, 1), IPAddress(), IPAddress(255, 255, 255, 0));
    }
    return;
  }
  if (ip == _activeIP) return;

  _activeIP = ip;
  char line1[9], line2[9];
  snprintf(line1, sizeof(line1), "%u.%u.", ip[0], ip[1]);
  snprintf(line2, sizeof(line2), "%u.%u", ip[2], ip[3]);
  FrontPanel::setIdleText(line1, line2);
  startReceiver();
}

void DmxModule::startReceiver() {
  _udp.stop();
  if (_sacn) {
    if (!_receiver) {
      _receiver = new LXSACN();
      _receiver->setUniverse(_universe);
    }
    _udp.beginMulticast(IPAddress(239, 255, 0, _universe), _receiver->dmxPort());
  } else {
    const IPAddress mask = openknxNetwork.subnetMask();
    if (!_receiver) {
      LXArtNet *artnet = new LXArtNet(_activeIP, mask);
      artnet->setSubnetUniverse(_universe >> 4, _universe & 0x0F);
      _receiver = artnet;
    } else {
      static_cast<LXArtNet *>(_receiver)->setLocalIP(_activeIP, mask);
    }
    _udp.begin(_receiver->dmxPort());
    static_cast<LXArtNet *>(_receiver)->send_art_poll_reply(&_udp);
  }
  logInfoP("Empfange %s, Universum %u", _sacn ? "sACN" : "Art-Net", _universe);
}

void DmxModule::receive() {
  if (_netActive && millis() - _lastPacket >= _netTimeoutMs) {
    _netActive = false;
    logInfoP("Keine Netzwerkdaten mehr, KNX-Werte gelten");
    sendState(KoDMX_NetState, false, DPT_State);
    updateOutput();
  }
  if (!_receiver || _activeIP == IPAddress()) return;

  bool received = false;
  for (int n = 0; n < MAX_PACKETS_PER_LOOP; n++) {
    if (_receiver->readDMXPacket(&_udp) != RESULT_DMX_RECEIVED) break;
    const int count = constrain(_receiver->numberOfSlots(), 0, (int)DmxOutput::SLOTS);
    for (int i = 0; i < count; i++) _netSlots[i] = _receiver->getSlot(i + 1);
    received = true;
  }
  if (!received) return;

  _lastPacket = millis();
  FrontPanel::pulseLed(FrontPanel::LED_ETH_RX);
  if (_active) FrontPanel::pulseLed(FrontPanel::LED_DMX_TX);
  if (!_netActive) {
    _netActive = true;
    logInfoP("Netzwerkdaten empfangen, Vorrang vor KNX");
    sendState(KoDMX_NetState, true, DPT_State);
  }
  updateOutput();
}

void DmxModule::updateLights() {
  const uint32_t now = millis();
  const uint32_t elapsed = now - _lastTick;
  _lastTick = now;

  for (DmxChannel &channel : _channels) {
    if (!channel.enabled()) continue;
    channel.light.tick(elapsed);
    channel.sendChangedState();
  }
  updateOutput();

  if (knx.progMode() != _progMode) {
    _progMode = knx.progMode();
    FrontPanel::setProgMode(_progMode);
  }
}

// Bei abgeschalteter DMX-Ausgabe bleibt das zuletzt gesendete Bild stehen.
void DmxModule::updateOutput(bool force) {
  if (!_active && !force) return;

  uint8_t slots[DmxOutput::SLOTS];
  memcpy(slots, _netSlots, sizeof(slots));
  if (!_netActive)
    for (const DmxChannel &channel : _channels)
      if (channel.enabled()) channel.light.write(slots);

  if (!force && memcmp(slots, _outSlots, sizeof(slots)) == 0) return;
  memcpy(_outSlots, slots, sizeof(slots));
  DmxOutput::setSlots(slots, sizeof(slots));

  bool lightsOn = false;
  for (uint8_t value : slots) lightsOn |= value != 0;
  if (lightsOn != _lightsOn) {
    _lightsOn = lightsOn;
    FrontPanel::setLed(FrontPanel::LED_LIGHTS, lightsOn);
    sendState(KoDMX_LightsState, lightsOn, DPT_Switch);
  }
}

void DmxModule::setActive(bool active) {
  if (active == _active) return;
  _active = active;
  logInfoP(active ? "DMX aktiviert" : "DMX deaktiviert");
  FrontPanel::setLed(FrontPanel::LED_DMX_ACTIVE, active);
  FrontPanel::showMessage("DMX Mode", active ? "ACTIVE" : "INACTIVE");
  sendState(KoDMX_ActiveState, active, DPT_Switch);
  updateOutput();
}

void DmxModule::allOff() {
  logInfoP("Alles aus");
  memset(_netSlots, 0, sizeof(_netSlots));
  for (DmxChannel &channel : _channels) channel.light.offNow();
  updateOutput(true);
  FrontPanel::showMessage("Lights", "OFF");
}

void DmxModule::handleKeys() {
  switch (FrontPanel::pollKey()) {
    case FrontPanel::KEY_RESET:
      FrontPanel::showMessage("Reset...", "");
      openknx.restart();
      break;
    case FrontPanel::KEY_PROG:
      knx.toggleProgMode();
      break;
    case FrontPanel::KEY_DMX_TOGGLE:
      setActive(!_active);
      break;
    case FrontPanel::KEY_LIGHTS_OFF:
      allOff();
      break;
    default:
      break;
  }
}

void DmxModule::showInformations() {
  openknx.logger.logWithPrefixAndValues("DMX", "%s, Universum %u, Ausgabe %s, Quelle %s", _sacn ? "sACN" : "Art-Net", _universe,
                                        _active ? "aktiv" : "inaktiv", _netActive ? "Netzwerk" : "KNX");
}
