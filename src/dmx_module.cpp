#include "dmx_module.h"

#include <ETH.h>
#include <LXArtNet.h>
#include <LXSACN.h>
#include <NetworkModule.h>

#include "front_panel.h"
#include "pins.h"
#include "status_leds.h"

DmxModule openknxDmxModule;

namespace {
constexpr uint32_t TICK_MS = 20;
constexpr uint32_t FALLBACK_AFTER_MS = 30000;
constexpr uint32_t ETH_MISSING_RESTART_MS = 30000;
constexpr int MAX_PACKETS_PER_LOOP = 4;

// Schreibt Rohdaten in ein Statusobjekt. Nicht verwendete Objekte koennen kleiner sein.
void writeRaw(GroupObject &ko, const uint8_t *data, size_t length, bool send) {
  if (ko.valueSize() < length) return;
  memcpy(ko.valueRef(), data, length);
  if (send)
    ko.objectWritten();
  else
    ko.commFlag(Ok);
}
}  // namespace

// ---------------------------------------------------------------- DmxChannel

void DmxChannel::begin(uint8_t index) { _channelIndex = index; }

void DmxChannel::setup(bool configured) {
  _enabled = configured && ParamDMX_ChEnabled;
  if (!_enabled) return;

  Light::Config config;
  config.type = (Light::Type)ParamDMX_ChType;
  config.start = ParamDMX_ChStart;
  config.order = ParamDMX_ChOrder;
  config.fadeMs = ParamDMX_ChFade;
  config.dimSeconds = ParamDMX_ChDimTime;
  config.onFull = ParamDMX_ChOnMode;
  config.offAfterEffect = ParamDMX_ChFxAfter;
  light.configure(config);

  Effect::Config effect;
  effect.durationMs = ParamDMX_ChFxDuration * 1000UL;
  effect.holdMs = ParamDMX_ChFxHold * 1000UL;
  effect.min = ParamDMX_ChFxMin;
  effect.max = ParamDMX_ChFxMax;
  effect.randomBorders = ParamDMX_ChFxRandom;
  effect.useWhite = ParamDMX_ChFxWhite;
  effect.phase = ParamDMX_ChFxPhase;
  effect.colorCount = ParamDMX_ChFxColors;
  // Sechs Farben liegen im Speicher direkt hintereinander, je R, G, B, W
  static_assert(DMX_ChFxWhite6 - DMX_ChFxColor1 + 1 == sizeof(effect.colors), "Farbtabelle passt nicht zur ETS-Applikation");
  memcpy(effect.colors, knx.paramData(DMX_ParamCalcIndex(DMX_ChFxColor1)), sizeof(effect.colors));
  light.configureEffect(effect, esp_random());

  _splitWhite = ParamDMX_ChSplitWhite;
  if (!light.addressValid()) logErrorP("Startadresse %u: Leuchte liegt nicht vollstaendig im Universum", config.start);

  // Statusobjekte sofort lesbar machen, ohne beim Start zu senden
  KoDMX_ChSwitchState.valueNoSend(false, DPT_Switch);
  KoDMX_ChBrightnessState.valueNoSend((uint8_t)0, DPT_Scaling);
  sendColor(_sentColor, false);
  KoDMX_ChFxState.valueNoSend(false, DPT_State);
  KoDMX_ChFxNumber.valueNoSend((uint8_t)0, DPT_Value_1_Ucount);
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
      const uint8_t *data = ko.valueRef();
      uint8_t rgbw[4];
      light.color(rgbw);
      if (light.type() == Light::RGBW && !_splitWhite) {
        // DPT 251.600: R, G, B, W, reserviert, Gueltigkeit (Bit 3 = R ... Bit 0 = W)
        if (ko.valueSize() < 6) return;
        for (int i = 0; i < 4; i++)
          if (data[5] & (0x08 >> i)) rgbw[i] = data[i];
      } else {
        if (ko.valueSize() < 3) return;
        memcpy(rgbw, data, 3);  // der Weissanteil bleibt
      }
      light.setColor(rgbw);
      break;
    }
    case DMX_KoChWhite: {
      uint8_t rgbw[4];
      light.color(rgbw);
      rgbw[3] = ko.valueRef()[0];
      light.setColor(rgbw);
      break;
    }
    case DMX_KoChFxStart:
      startEffect(ko.value(DPT_Start) ? ParamDMX_ChFxType : Effect::NONE);
      break;
    case DMX_KoChFxSelect:
      startEffect(ko.valueRef()[0]);
      break;
  }
}

void DmxChannel::startEffect(uint8_t type) {
  if (type == Effect::NONE)
    light.stopEffect();
  else if (!light.startEffect(type))
    logErrorP("Effekt %u ist unbekannt oder fuer diesen Leuchtentyp nicht geeignet", type);
}

void DmxChannel::sendColor(const uint8_t rgbw[4], bool send) {
  if (light.type() == Light::DIMMER) return;
  if (light.type() == Light::RGBW && !_splitWhite) {
    const uint8_t data[6] = {rgbw[0], rgbw[1], rgbw[2], rgbw[3], 0, 0x0F};
    writeRaw(KoDMX_ChColorState, data, sizeof(data), send);
    return;
  }
  if (!send || memcmp(rgbw, _sentColor, 3) != 0) writeRaw(KoDMX_ChColorState, rgbw, 3, send);
  if (light.type() == Light::RGBW && (!send || rgbw[3] != _sentColor[3])) writeRaw(KoDMX_ChWhiteState, &rgbw[3], 1, send);
}

void DmxChannel::sendChangedState() {
  if (!_enabled || light.dimming()) return;

  if (light.effect() != _sentEffect) {
    const bool wasActive = _sentEffect != Effect::NONE;
    _sentEffect = light.effect();
    const bool active = _sentEffect != Effect::NONE;
    if (active != wasActive) KoDMX_ChFxState.value(active, DPT_State);
    KoDMX_ChFxNumber.value(_sentEffect, DPT_Value_1_Ucount);
  }
  if (light.on() != _sentOn) {
    _sentOn = light.on();
    KoDMX_ChSwitchState.value(_sentOn, DPT_Switch);
  }
  if (light.brightness() != _sentBrightness) {
    _sentBrightness = light.brightness();
    writeRaw(KoDMX_ChBrightnessState, &_sentBrightness, 1, true);
  }
  uint8_t rgbw[4];
  light.color(rgbw);
  if (memcmp(rgbw, _sentColor, sizeof(rgbw)) != 0) {
    sendColor(rgbw, true);
    memcpy(_sentColor, rgbw, sizeof(rgbw));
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
  StatusLeds::begin(PIN_STATUS_LEDS, configured ? ParamDMX_LedBrightness : 0);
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
    // Ein Einschaltbefehl ueber KNX hebt die Dunkelschaltung auf, aber nur fuer diese Leuchte
    if (_blackout && !_netActive && channel.light.on()) {
      _blackout = false;
      memset(_netSlots, 0, sizeof(_netSlots));
    }
  }
  updateOutput();
  updateStatusLeds();

  if (knx.progMode() != _progMode) {
    _progMode = knx.progMode();
    FrontPanel::setProgMode(_progMode);
  }
}

// Die LEDs zeigen, was die ersten beiden Leuchten wirklich bekommen, auch aus dem Netzwerk
void DmxModule::updateStatusLeds() {
  for (int i = 0; i < StatusLeds::COUNT && i < DMX_ChannelCount; i++) {
    uint8_t rgb[3] = {0, 0, 0};
    if (_channels[i].enabled()) _channels[i].light.preview(_shownSlots, rgb);
    StatusLeds::set(i, rgb);
  }
  StatusLeds::update();
}

// Bei abgeschalteter DMX-Ausgabe bleibt das zuletzt gesendete Bild stehen.
void DmxModule::updateOutput(bool force) {
  if (_active || force) {
    memcpy(_outSlots, _netSlots, sizeof(_outSlots));
    if (!_netActive)
      for (const DmxChannel &channel : _channels)
        if (channel.enabled()) channel.light.write(_outSlots);
  }

  static const uint8_t DARK[DmxOutput::SLOTS] = {0};
  const uint8_t *slots = _blackout ? DARK : _outSlots;
  if (force || memcmp(slots, _shownSlots, sizeof(_shownSlots)) != 0) {
    memcpy(_shownSlots, slots, sizeof(_shownSlots));
    DmxOutput::setSlots(_shownSlots, sizeof(_shownSlots));
  }

  bool lightsOn = false;
  for (uint8_t value : _shownSlots) lightsOn |= value != 0;
  // Effekte wie Atmen oder Gewitter werden kurz dunkel, die Leuchte gilt trotzdem als an
  if (_active && !_netActive && !_blackout)
    for (const DmxChannel &channel : _channels)
      lightsOn |= channel.enabled() && channel.light.on() && channel.light.addressValid();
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

// Aus und wieder an. Aus gilt bis zum naechsten Druck auch fuer Art-Net/sACN.
void DmxModule::toggleLights() {
  if (_blackout) {
    _blackout = false;
    for (int i = 0; i < DMX_ChannelCount; i++) {
      if (!_channels[i].enabled() || _savedBrightness[i] == 0) continue;
      _channels[i].light.setBrightness(_savedBrightness[i]);
      if (_savedEffect[i] != Effect::NONE) _channels[i].light.startEffect(_savedEffect[i]);
    }
  } else if (_lightsOn) {
    _blackout = true;
    for (int i = 0; i < DMX_ChannelCount; i++) {
      Light &light = _channels[i].light;
      _savedBrightness[i] = _channels[i].enabled() ? light.brightness() : 0;
      _savedEffect[i] = light.effect();
      if (_channels[i].enabled()) light.offNow();
    }
  } else if (_active && !_netActive) {
    for (DmxChannel &channel : _channels)
      if (channel.enabled()) channel.light.switchTo(true);
  } else {
    // Das Pult sendet selbst nur Nullen oder die Ausgabe ist eingefroren
    FrontPanel::showMessage(_active ? "Network" : "DMX", _active ? "is dark" : "INACTIVE");
    return;
  }
  logInfoP(_blackout ? "Licht aus" : "Licht an");
  updateOutput();
  FrontPanel::showMessage("Lights", _blackout ? "OFF" : "ON");
}

// Seiten: IP-Adresse (Daueranzeige), Protokoll und Universum, Ausgabe und Quelle, KNX-Adresse.
// Die zweite Zeile hat nur sieben Zeichen, rechts daneben steht das Lebenszeichen.
void DmxModule::nextPage() {
  _page = FrontPanel::pageActive() ? (_page + 1) % 4 : 1;
  char line1[9] = "KNX addr", line2[9];
  switch (_page) {
    case 1:
      snprintf(line2, sizeof(line2), "Uni %u", _universe);
      FrontPanel::setPage(_sacn ? "sACN" : "Art-Net", line2);
      break;
    case 2:
      FrontPanel::setPage(_active ? "DMX on" : "DMX off", _blackout ? "dark" : _netActive ? "Network" : "KNX");
      break;
    case 3: {
      const uint16_t address = knx.individualAddress();
      const unsigned area = address >> 12, line = (address >> 8) & 0x0F, device = address & 0xFF;
      if (snprintf(line2, sizeof(line2), "%u.%u.%u", area, line, device) > 7) {
        snprintf(line1, sizeof(line1), "KNX%u.%u", area, line);
        snprintf(line2, sizeof(line2), ".%u", device);
      }
      FrontPanel::setPage(line1, line2);
      break;
    }
    default:
      FrontPanel::clearPage();
      break;
  }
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
    case FrontPanel::KEY_LIGHTS_TOGGLE:
      toggleLights();
      break;
    case FrontPanel::KEY_PAGE:
      nextPage();
      break;
    default:
      break;
  }
}

void DmxModule::showInformations() {
  openknx.logger.logWithPrefixAndValues("DMX", "%s, Universum %u, Ausgabe %s, Quelle %s", _sacn ? "sACN" : "Art-Net", _universe,
                                        _active ? "aktiv" : "inaktiv", _netActive ? "Netzwerk" : "KNX");
}
