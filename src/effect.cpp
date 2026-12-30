#include "effect.h"

#include <cmath>

namespace {
constexpr float CANDLE_COLOR[Effect::COMPONENTS] = {255, 110, 15, 0};
constexpr float PI_F = 3.14159265f;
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
  return !dimmer || (type != RAINBOW && type != SEQUENCE);
}

void Effect::start(Type type, bool dimmer, const uint8_t base[COMPONENTS], const float initial[COMPONENTS]) {
  _type = type;
  _dimmer = dimmer;
  _period = _config.durationMs;
  if (type == MOVING) _period = 2 * _config.durationMs;
  if (type == SEQUENCE) _period = _config.colorCount * (_config.durationMs + _config.holdMs);
  _time = static_cast<uint64_t>(_period) * _config.phase / 100;

  for (int i = 0; i < COMPONENTS; i++) {
    _base[i] = base[i];
    _levels[i] = initial[i];
    _up[i] = false;
    if (type == MOVING) nextBorder(i);  // zuerst aufwaerts
  }
  _flicker = _config.max;
  _flickerLeft = 0;
  if (type != MOVING || !_config.randomBorders) render();
}

void Effect::tick(uint32_t elapsedMs) {
  if (_type == NONE) return;
  _time = (static_cast<uint64_t>(_time) + elapsedMs) % _period;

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
  if (_type == CANDLE) {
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

// Meist hell, selten tief einbrechend
void Effect::nextFlicker() {
  const float depth = random(0, 1);
  _flickerTarget = _config.max - (_config.max - _config.min) * depth * depth * depth;
  _flickerLeft = static_cast<uint32_t>(random(60, 240));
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
      for (int i = 0; i < 3; i++) {
        // Abstand zur Grundfarbe auf dem Farbkreis, in Sechsteln (0..3)
        float distance = std::fabs(position * 6 - 2 * i);
        if (distance > 3) distance = 6 - distance;
        _levels[i] = distance <= 1 ? 255 : distance >= 2 ? 0 : 255 * (2 - distance);
      }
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
    default:
      break;
  }
}
