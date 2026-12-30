#pragma once
#include <cstdint>

#include "effect.h"

// Zustand einer Leuchte mit 1 (Dimmer), 3 (RGB) oder 4 (RGBW) DMX-Slots. Farbton und
// Helligkeit sind getrennt, mit Ueberblenden und relativem Dimmen. Ohne Abhaengigkeit
// von Arduino oder KNX (testbar am PC).
class Light {
 public:
  enum Type : uint8_t { DIMMER = 0, RGB = 1, RGBW = 2 };  // Werte wie in der ETS

  struct Config {
    Type type = RGBW;
    uint16_t start = 1;      // DMX-Adresse des ersten Slots
    uint8_t order = 0;       // 0 RGB, 1 RBG, 2 GRB, 3 GBR, 4 BRG, 5 BGR; Weiss folgt immer danach
    uint16_t fadeMs = 0;
    uint8_t dimSeconds = 4;  // Dauer 0 bis 100 %
    bool onFull = false;     // Einschalten mit 100 % statt letzter Helligkeit
    bool offAfterEffect = true;  // nach dem Effekt aus statt vorheriger Zustand
  };

  // Farbe nach dem ersten Einschalten: RGB alle Kanaele, RGBW nur Weiss
  void configure(const Config &config);
  bool addressValid() const;  // liegen alle Slots im Universum?

  void switchTo(bool on);
  void setBrightness(uint8_t value);  // 0 schaltet aus, die Helligkeit bleibt gemerkt
  void setColor(const uint8_t rgbw[4]);  // alles 0 schaltet aus, bei RGB wird W ignoriert
  void dim(bool up, uint8_t stepCode);  // DPT 3.007: 0 = Stopp, 1 = 100 %, 2 = 50 % ...
  void offNow();  // aus ohne Ueberblenden

  // Ein Effekt ersetzt die Farbe, Helligkeit und Dimmen wirken weiter. Ausschalten und
  // Farbbefehle beenden ihn. false: Effekt unbekannt oder fuer den Leuchtentyp ungeeignet.
  void configureEffect(const Effect::Config &config, uint32_t seed) { _effect.configure(config, seed); }
  bool startEffect(uint8_t type);
  void stopEffect();
  Effect::Type effect() const { return _effect.type(); }

  void tick(uint32_t elapsedMs);
  void write(uint8_t *slots) const;  // slots[0] ist DMX-Adresse 1

  // Anzeigefarbe der Leuchte aus den tatsaechlich ausgegebenen Slots, fuer eine RGB-Status-LED.
  // Weissanteil und Dimmer erscheinen warmweiss.
  void preview(const uint8_t *slots, uint8_t rgb[3]) const;

  Type type() const { return _config.type; }
  bool on() const { return _on; }
  bool dimming() const { return _dimming; }
  uint8_t brightness() const;  // 0, wenn aus
  void color(uint8_t rgbw[4]) const;  // Sollfarbe inklusive Helligkeit

 private:
  static constexpr int MAX_SLOTS = Effect::COMPONENTS;
  int componentAt(int slot) const;  // Farbkomponente (R, G, B, W) eines Slots
  int slotCount() const { return _config.type == DIMMER ? 1 : _config.type == RGB ? 3 : 4; }
  void computeTarget();
  void retarget(bool immediate);

  Config _config;
  Effect _effect;
  bool _onBeforeEffect = false;
  bool _on = false;
  bool _dimming = false;
  bool _fading = false;
  float _brightness = 255;  // 1..255, bleibt beim Ausschalten erhalten
  float _dimTarget = 0;
  uint8_t _hue[MAX_SLOTS] = {0, 0, 0, 255};  // groesste Komponente ist 255
  float _from[MAX_SLOTS] = {0};
  float _to[MAX_SLOTS] = {0};
  float _current[MAX_SLOTS] = {0};
  uint32_t _fadeElapsed = 0;
};
