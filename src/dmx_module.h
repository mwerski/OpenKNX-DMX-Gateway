#pragma once
#include <LXDMXEthernet.h>
#include <NetworkUdp.h>
#include <OpenKNX.h>

#include "dmx_output.h"
#include "light.h"

// Eine Leuchte mit ihren KNX-Objekten und ETS-Parametern.
class DmxChannel : public OpenKNX::Channel {
 public:
  void begin(uint8_t index);
  const std::string name() override { return "DMX-Leuchte"; }
  void setup(bool configured) override;
  void processInputKo(GroupObject &ko) override;
  void sendChangedState();

  bool enabled() const { return _enabled; }
  Light light;

 private:
  void startEffect(uint8_t type);
  void sendColor(const uint8_t rgbw[4], bool send);

  bool _enabled = false;
  bool _splitWhite = false;  // RGB und Weiss als getrennte Objekte statt DPT 251.600
  bool _sentOn = false;
  uint8_t _sentBrightness = 0;
  uint8_t _sentEffect = 0;
  uint8_t _sentColor[4] = {0, 0, 0, 0};
};

// Empfaengt Art-Net/sACN, mischt die KNX-Leuchten dazu und gibt DMX aus.
// Vorrang: Netzwerkdaten; bleiben sie laenger als NetTimeout aus, gelten in den
// belegten Slots die KNX-Werte. Alle uebrigen Slots behalten den letzten Netzwerkwert.
class DmxModule : public OpenKNX::Module {
 public:
  const std::string name() override { return "DMX"; }
  const std::string version() override { return ""; }
  void setup(bool configured) override;
  void loop(bool configured) override;
  void processInputKo(GroupObject &ko) override;
  void processAfterStartupDelay() override;
  void showInformations() override;

  void setOutputFault() { _fault = true; }

 private:
  void updateNetwork(bool configured);
  void startReceiver();
  void receive();
  void handleKeys();
  void updateLights();
  void updateOutput(bool force = false);
  void updateStatusLeds();
  void setActive(bool active);
  void allOff();
  void toggleLights();
  void nextPage();
  void sendState(GroupObject &ko, bool value, const Dpt &dpt);

  DmxChannel _channels[DMX_ChannelCount];
  NetworkUDP _udp;
  LXDMXEthernet *_receiver = nullptr;
  bool _sacn = false;
  uint8_t _universe = 0;
  uint32_t _netTimeoutMs = 10000;

  uint8_t _netSlots[DmxOutput::SLOTS] = {0};
  uint8_t _outSlots[DmxOutput::SLOTS] = {0};    // Bild ohne Dunkelschaltung
  uint8_t _shownSlots[DmxOutput::SLOTS] = {0};  // tatsaechlich ausgegeben
  bool _netActive = false;
  uint32_t _lastPacket = 0;
  uint32_t _lastTick = 0;

  IPAddress _activeIP;
  bool _linkUp = false;
  uint32_t _linkUpSince = 0;
  bool _fallbackUsed = false;
  uint32_t _ethMissingSince = 0;

  bool _active = true;
  bool _lightsOn = false;
  // Taster LICHT: Ausgabe bleibt dunkel, auch gegenueber Art-Net/sACN
  bool _blackout = false;
  uint8_t _savedBrightness[DMX_ChannelCount] = {0};  // 0 = war aus
  uint8_t _savedEffect[DMX_ChannelCount] = {0};
  uint8_t _page = 0;
  bool _fault = false;
  bool _progMode = false;
};

extern DmxModule openknxDmxModule;
