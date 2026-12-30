#include "effect.h"

#include <cmath>

namespace {
constexpr float CANDLE_COLOR[Effect::COMPONENTS] = {255, 110, 15, 0};
constexpr float LIGHTNING_COLOR[Effect::COMPONENTS] = {180, 200, 255, 255};
constexpr float PI_F = 3.14159265f;
constexpr float BREATH_BLEND = 0.15f;       // Anteil des Atemzugs, in dem die Farbe wechselt
constexpr uint32_t FLASH_GAP_MS = 400;      // hoechstens drei Blitze je Sekunde (Photosensibilitaet)
constexpr float FLASH_DECAY_MS = 120;

// Sonnenaufgang: tiefrot, orange, warmweiss
struct SunStep { float position; float color[Effect::COMPONENTS]; };
constexpr SunStep SUN[] = {{0, {3, 0, 0, 0}}, {0.3f, {90, 12, 0, 0}}, {0.6f, {200, 70, 5, 30}}, {1, {255, 170, 70, 255}}};

// Pegel einer Grundfarbe (0 R, 1 G, 2 B) an einer Position 0..1 auf dem Farbkreis
float hueLevel(float position, int component) {
  float distance = std::fabs(position * 6 - 2 * component);  // in Sechsteln (0..3)
  if (distance > 3) distance = 6 - distance;
  return distance <= 1 ? 255 : distance >= 2 ? 0 : 255 * (2 - distance);
}
}  // namespace

void Effect::configure(const Config &config, uint32_t seed) {
  _config = config;
  if (_config.durationMs == 0) _config.durationMs = 1;
  if (_config.min > _config.max) {
    _config.min = config.max;
    _config.max = config.min;
  }
  if (_config.colorCount < 2) _config.colorCount = 2;
  if (_config.colorCount > MAX_COLORS) _config.colorCount = MAX_COLORS;
  _config.phase %= 100;
  _random = seed ? seed : 1;
}

bool Effect::supported(uint8_t type, bool dimmer) {
  if (type == NONE || type >= TYPE_COUNT) return false;
  if (!dimmer) return true;
  return type == MOVING || type == CANDLE || type == BREATHE || type == FIRE || type == LIGHTNING || type == SUNRISE;
}

void Effect::start(Type type, bool dimmer, const uint8_t base[COMPONENTS], const float initial[COMPONENTS]) {
  _type = type;
  _dimmer = dimmer;
  _period = _config.durationMs;
  if (type == MOVING) _period = 2 * _config.durationMs;
  if (type == SEQUENCE) _period = _config.colorCount * (_config.durationMs + _config.holdMs);
  if (type == BREATHE_SEQUENCE) _period = _config.colorCount * _config.durationMs;
  if (type == RANDOM_COLORS) _period = _config.durationMs + _config.holdMs;
  _time = type == SUNRISE ? 0 : static_cast<uint64_t>(_period) * _config.phase / 100;

  for (int i = 0; i < COMPONENTS; i++) {
    _base[i] = base[i];
    _levels[i] = initial[i];
    _up[i] = false;
    if (type == MOVING) nextBorder(i);  // zuerst aufwaerts
  }
  _flicker = type == LIGHTNING ? _config.min : _config.max;
  _flickerLeft = type == LIGHTNING ? FLASH_GAP_MS : 0;
  _flashes = 0;
  _huePosition = random(0, 1);
  nextColor();
  nextColor();  // Ausgangs- und Zielfarbe belegen
  if (type != MOVING || !_config.randomBorders) render();
}

void Effect::tick(uint32_t elapsedMs) {
  if (_type == NONE) return;
  const uint64_t time = static_cast<uint64_t>(_time) + elapsedMs;
  if (_type == SUNRISE) {
    _time = time < _period ? time : _period;  // laeuft einmal und bleibt dann stehen
  } else {
    _time = time % _period;
    if (time >= _period) nextColor();
  }

  if (_type == MOVING && _config.randomBorders) {
    // Gleiche Geschwindigkeit fuer alle Komponenten; durch die zufaelligen Umkehrpunkte
    // laufen sie auseinander und ergeben wechselnde Farben.
    const float step = float(_config.max - _config.min) * elapsedMs / _config.durationMs;
    for (int i = 0; i < COMPONENTS; i++) {
      const bool used = _dimmer ? i == 0 : i < 3 || _config.useWhite;
      if (!used) {
        _levels[i] = 0;
        continue;
      }
      const float distance = _target[i] - _levels[i];
      if (std::fabs(distance) <= step) {
        _levels[i] = _target[i];
        nextBorder(i);
      } else {
        _levels[i] += distance > 0 ? step : -step;
      }
    }
    return;
  }
  if (_type == LIGHTNING) tickLightning(elapsedMs);
  if (_type == CANDLE || _type == FIRE) {
    if (_flickerLeft == 0) nextFlicker();
    const uint32_t part = elapsedMs < _flickerLeft ? elapsedMs : _flickerLeft;
    _flicker += (_flickerTarget - _flicker) * part / _flickerLeft;
    _flickerLeft -= part;
  }
  render();
}

float Effect::random(float from, float to) {
  _random ^= _random << 13;
  _random ^= _random >> 17;
  _random ^= _random << 5;
  return from + (to - from) * (_random >> 8) / 16777215.0f;
}

// Abwechselnd ein Umkehrpunkt in der oberen und in der unteren Haelfte des Bereichs
void Effect::nextBorder(int component) {
  const float middle = (_config.min + _config.max) / 2.0f;
  _up[component] = !_up[component];
  _target[component] = _up[component] ? random(middle, _config.max) : random(_config.min, middle);
}

// Naechste Zufallsfarbe, mindestens ein Sechstel des Farbkreises von der letzten entfernt
void Effect::nextColor() {
  _huePosition = std::fmod(_huePosition + random(1 / 6.0f, 5 / 6.0f), 1.0f);
  for (int i = 0; i < COMPONENTS; i++) {
    _colorFrom[i] = _colorTo[i];
    _colorTo[i] = i < 3 ? hueLevel(_huePosition, i) : 0;
  }
}

// Gruppen aus ein bis drei abklingenden Blitzen, dazwischen eine zufaellige Pause
void Effect::tickLightning(uint32_t elapsedMs) {
  _flicker = _config.min + (_flicker - _config.min) * std::exp(-float(elapsedMs) / FLASH_DECAY_MS);
  if (elapsedMs < _flickerLeft) {
    _flickerLeft -= elapsedMs;
    return;
  }
  _flicker = random((_config.min + _config.max) / 2.0f, _config.max);
  if (_flashes > 0) {
    _flashes--;
  } else {
    _flashes = static_cast<int>(random(0, 2.99f));
  }
  _flickerLeft = FLASH_GAP_MS;
  _flickerLeft += static_cast<uint32_t>(_flashes > 0 ? random(0, 300) : random(0.3f, 1.7f) * _config.durationMs);
}

// Kerze: meist hell, selten tief einbrechend. Kaminfeuer: unruhiger, ueber den ganzen Bereich
void Effect::nextFlicker() {
  if (_type == FIRE) {
    _flickerTarget = random(_config.min, _config.max);
    _flickerLeft = static_cast<uint32_t>(random(80, 300));
    return;
  }
  const float depth = random(0, 1);
  _flickerTarget = _config.max - (_config.max - _config.min) * depth * depth * depth;
  _flickerLeft = static_cast<uint32_t>(random(60, 240));
}

// Die Farbe wechselt im dunklen Teil zu Beginn des Atemzugs, auch bei Minimalwert ueber 0 ohne Sprung
void Effect::breathe(float position, const float from[COMPONENTS], const float to[COMPONENTS]) {
  const float wave = (1 - std::cos(2 * PI_F * position)) / 2;
  const float level = (_config.min + (_config.max - _config.min) * wave) / 255;
  const float mix = position < BREATH_BLEND ? position / BREATH_BLEND : 1;
  for (int i = 0; i < COMPONENTS; i++) _levels[i] = (from[i] + (to[i] - from[i]) * mix) * level;
}

void Effect::render() {
  const float position = float(_time) / _period;
  switch (_type) {
    case MOVING:  // feste Grenzen: Dreieck, die Komponenten gleichmaessig versetzt
      for (int i = 0; i < COMPONENTS; i++) {
        const int count = _dimmer ? 1 : _config.useWhite ? 4 : 3;
        const float p = std::fmod(position + float(i) / count, 1.0f);
        const float triangle = p < 0.5f ? 2 * p : 2 - 2 * p;
        _levels[i] = i < count ? _config.min + (_config.max - _config.min) * triangle : 0;
      }
      break;
    case RAINBOW:
      for (int i = 0; i < 3; i++) _levels[i] = hueLevel(position, i);
      _levels[3] = 0;
      break;
    case SEQUENCE: {
      const uint32_t slot = _config.durationMs + _config.holdMs;
      const int index = _time / slot;
      const uint32_t inSlot = _time % slot;
      const uint8_t *from = _config.colors[index];
      const uint8_t *to = _config.colors[(index + 1) % _config.colorCount];
      const float mix = inSlot <= _config.holdMs ? 0 : float(inSlot - _config.holdMs) / _config.durationMs;
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = from[i] + (to[i] - from[i]) * mix;
      break;
    }
    case CANDLE:
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = CANDLE_COLOR[i] * _flicker / 255;
      break;
    case BREATHE: {
      const float wave = (1 - std::cos(2 * PI_F * position)) / 2;
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = _base[i] * (_config.min + (_config.max - _config.min) * wave) / 255;
      break;
    }
    case BREATHE_RANDOM:
      breathe(position, _colorFrom, _colorTo);
      break;
    case BREATHE_SEQUENCE: {
      const int index = _time / _config.durationMs;
      float from[COMPONENTS], to[COMPONENTS];
      for (int i = 0; i < COMPONENTS; i++) {
        from[i] = _config.colors[(index + _config.colorCount - 1) % _config.colorCount][i];
        to[i] = _config.colors[index][i];
      }
      breathe(float(_time % _config.durationMs) / _config.durationMs, from, to);
      break;
    }
    case RANDOM_COLORS: {
      const float mix = _time <= _config.holdMs ? 0 : float(_time - _config.holdMs) / _config.durationMs;
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = _colorFrom[i] + (_colorTo[i] - _colorFrom[i]) * mix;
      break;
    }
    case FIRE: {  // je heller, desto gelber
      const float range = _config.max - _config.min;
      const float heat = range > 0 ? (_flicker - _config.min) / range : 1;
      const float color[COMPONENTS] = {255, 40 + 70 * heat, 8 * heat, 0};
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = color[i] * _flicker / 255;
      break;
    }
    case LIGHTNING:
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = (_dimmer ? 255 : LIGHTNING_COLOR[i]) * _flicker / 255;
      break;
    case SUNRISE: {
      int step = 0;
      while (step < 2 && position > SUN[step + 1].position) step++;
      const SunStep &from = SUN[step], &to = SUN[step + 1];
      const float mix = (position - from.position) / (to.position - from.position);
      for (int i = 0; i < COMPONENTS; i++) _levels[i] = (from.color[i] + (to.color[i] - from.color[i]) * mix) * _config.max / 255;
      break;
    }
    default:
      break;
  }
}
