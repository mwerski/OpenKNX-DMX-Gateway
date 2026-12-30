#pragma once
#include <cstdint>

// Lichteffekte einer Leuchte. Liefert je Farbkomponente (R, G, B, W) einen Pegel von 0 bis 255
// ohne Helligkeit; Dimmen und Ueberblenden uebernimmt Light. Ohne Abhaengigkeit von Arduino oder KNX.
class Effect {
 public:
  static constexpr int COMPONENTS = 4;
  static constexpr int MAX_COLORS = 6;

  // Werte wie in der ETS und im Objekt "Effekt waehlen"
  enum Type : uint8_t { NONE = 0, MOVING = 1, RAINBOW = 2, SEQUENCE = 3, CANDLE = 4, BREATHE = 5,
                        BREATHE_RANDOM = 6, BREATHE_SEQUENCE = 7, RANDOM_COLORS = 8, FIRE = 9, LIGHTNING = 10,
                        SUNRISE = 11, TYPE_COUNT };

  struct Config {
    uint32_t durationMs = 10000;  // MOVING: min bis max, RAINBOW: Umlauf, SEQUENCE, RANDOM_COLORS: Uebergang,
                                  // BREATHE*: Atemzug, LIGHTNING: mittlere Pause, SUNRISE: Gesamtdauer
    uint32_t holdMs = 0;          // SEQUENCE, RANDOM_COLORS: Standzeit je Farbe
    uint8_t min = 20;             // MOVING, CANDLE, BREATHE*, FIRE, LIGHTNING
    uint8_t max = 255;
    bool randomBorders = true;    // MOVING: Umkehrpunkte zufaellig statt genau min/max
    bool useWhite = false;        // MOVING: Weisskanal mitbewegen
    uint8_t phase = 0;            // Versatz in Prozent, fuer mehrere Leuchten nebeneinander
    uint8_t colorCount = 3;       // SEQUENCE, BREATHE_SEQUENCE: 2..MAX_COLORS
    uint8_t colors[MAX_COLORS][COMPONENTS] = {{255, 0, 0, 0}, {0, 255, 0, 0}, {0, 0, 255, 0}};
  };

  void configure(const Config &config, uint32_t seed);

  // base: aktuelle Farbe der Leuchte (BREATHE); initial: Startpegel fuer MOVING
  void start(Type type, bool dimmer, const uint8_t base[COMPONENTS], const float initial[COMPONENTS]);
  void stop() { _type = NONE; }
  void tick(uint32_t elapsedMs);

  Type type() const { return _type; }
  const float *levels() const { return _levels; }

  static bool supported(uint8_t type, bool dimmer);  // Farbeffekte brauchen eine Farbleuchte

 private:
  float random(float from, float to);
  void nextBorder(int component);
  void nextFlicker();
  void nextColor();
  void tickLightning(uint32_t elapsedMs);
  void breathe(float position, const float from[COMPONENTS], const float to[COMPONENTS]);
  void render();

  Config _config;
  Type _type = NONE;
  bool _dimmer = false;
  uint32_t _random = 1;
  uint32_t _period = 1;
  uint32_t _time = 0;  // Position im Zyklus, 0.._period-1
  uint8_t _base[COMPONENTS] = {0};
  float _levels[COMPONENTS] = {0};
  float _target[COMPONENTS] = {0};
  bool _up[COMPONENTS] = {false};
  float _flicker = 0;
  float _flickerTarget = 0;
  uint32_t _flickerLeft = 0;
  int _flashes = 0;       // LIGHTNING: weitere Blitze dieser Gruppe
  float _huePosition = 0;  // Zufallsfarbe als Position auf dem Farbkreis, 0..1
  float _colorFrom[COMPONENTS] = {0};
  float _colorTo[COMPONENTS] = {0};
};
