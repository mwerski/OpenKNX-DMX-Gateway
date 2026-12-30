#pragma once
#include <cstdint>

// Zustand einer RGB-Leuchte: Farbton und Helligkeit getrennt, mit Ueberblenden
// und relativem Dimmen. Ohne Abhaengigkeit von Arduino oder KNX (testbar am PC).
class RgbLight {
 public:
  struct Config {
    uint16_t start = 1;  // DMX-Adresse des ersten Slots (1..510)
    uint8_t order = 0;   // 0 RGB, 1 RBG, 2 GRB, 3 GBR, 4 BRG, 5 BGR
    uint16_t fadeMs = 0;
    uint8_t dimSeconds = 4;  // Dauer 0 bis 100 %
    bool onFull = false;     // Einschalten mit 100 % statt letzter Helligkeit
  };

  void configure(const Config &config) { _config = config; }

  void switchTo(bool on);
  void setBrightness(uint8_t value);  // 0 schaltet aus, die Helligkeit bleibt gemerkt
  void setColor(uint8_t r, uint8_t g, uint8_t b);  // 0,0,0 schaltet aus
  void dim(bool up, uint8_t stepCode);  // DPT 3.007: 0 = Stopp, 1 = 100 %, 2 = 50 % ...
  void offNow();  // aus ohne Ueberblenden

  void tick(uint32_t elapsedMs);
  void write(uint8_t *slots) const;  // slots[0] ist DMX-Adresse 1

  bool on() const { return _on; }
  bool dimming() const { return _dimming; }
  uint8_t brightness() const;  // 0, wenn aus
  void color(uint8_t rgb[3]) const;  // Sollfarbe inklusive Helligkeit

 private:
  void retarget(bool immediate);

  Config _config;
  bool _on = false;
  bool _dimming = false;
  float _brightness = 255;  // 1..255, bleibt beim Ausschalten erhalten
  float _dimTarget = 0;
  uint8_t _hue[3] = {255, 255, 255};  // groesste Komponente ist 255
  float _from[3] = {0, 0, 0};
  float _to[3] = {0, 0, 0};
  float _current[3] = {0, 0, 0};
  uint32_t _fadeElapsed = 0;
  bool _fading = false;
};
