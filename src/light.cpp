#include "light.h"

namespace {
constexpr float MIN_BRIGHTNESS = 1;
constexpr float MAX_BRIGHTNESS = 255;
constexpr float WARM_WHITE[3] = {255, 170, 90};  // Darstellung von Weiss auf einer RGB-LED

uint8_t toByte(float value) {
  return value <= 0 ? 0 : value >= 255 ? 255 : static_cast<uint8_t>(value + 0.5f);
}
}  // namespace

void Light::configure(const Config &config) {
  _config = config;
  for (int i = 0; i < MAX_SLOTS; i++) _hue[i] = config.type == RGBW ? (i == 3 ? 255 : 0) : (i < slotCount() ? 255 : 0);
}

bool Light::addressValid() const { return _config.start >= 1 && _config.start + slotCount() - 1 <= 512; }

void Light::switchTo(bool on) {
  _dimming = false;
  if (on && !_on && _config.onFull) _brightness = MAX_BRIGHTNESS;
  _on = on;
  if (on)
    _onBeforeEffect = true;  // ausdruecklich eingeschaltet, bleibt nach dem Effekt an
  else
    _effect.stop();
  retarget(false);
}

void Light::setBrightness(uint8_t value) {
  _dimming = false;
  _on = value > 0;
  if (_on)
    _brightness = value;
  else
    _effect.stop();
  retarget(false);
}

void Light::setColor(const uint8_t rgbw[4]) {
  _dimming = false;
  _effect.stop();
  uint8_t max = 0;
  for (int i = 0; i < slotCount(); i++)
    if (rgbw[i] > max) max = rgbw[i];
  _on = max > 0;
  if (_on) {
    for (int i = 0; i < slotCount(); i++) _hue[i] = toByte(rgbw[i] * 255.0f / max);
    _brightness = max;
  }
  retarget(false);
}

void Light::dim(bool up, uint8_t stepCode) {
  if (stepCode == 0) {
    _dimming = false;
    return;
  }
  if (!_on) {
    if (!up) return;
    _on = true;
    _brightness = MIN_BRIGHTNESS;
  }
  const float amount = MAX_BRIGHTNESS / (1 << (stepCode - 1));
  _dimTarget = _brightness + (up ? amount : -amount);
  if (_dimTarget > MAX_BRIGHTNESS) _dimTarget = MAX_BRIGHTNESS;
  if (_dimTarget < MIN_BRIGHTNESS) _dimTarget = MIN_BRIGHTNESS;
  _dimming = true;
}

void Light::offNow() {
  _dimming = false;
  _on = false;
  _effect.stop();
  retarget(true);
}

bool Light::startEffect(uint8_t type) {
  if (!Effect::supported(type, _config.type == DIMMER)) return false;
  const bool wasOn = _on;
  if (_effect.type() == Effect::NONE) _onBeforeEffect = wasOn;
  float initial[MAX_SLOTS];
  for (int i = 0; i < MAX_SLOTS; i++) {
    initial[i] = _current[i] * 255.0f / _brightness;
    if (initial[i] > 255) initial[i] = 255;
  }
  if (!wasOn && _config.onFull) _brightness = MAX_BRIGHTNESS;
  _on = true;
  _effect.start((Effect::Type)type, _config.type == DIMMER, _hue, initial);
  retarget(false);
  return true;
}

void Light::stopEffect() {
  if (_effect.type() == Effect::NONE) return;
  _effect.stop();
  _dimming = false;
  if (_config.offAfterEffect || !_onBeforeEffect) _on = false;
  retarget(false);
}

void Light::tick(uint32_t elapsedMs) {
  const bool effect = _effect.type() != Effect::NONE;
  if (effect) _effect.tick(elapsedMs);
  if (_dimming) {
    const float step = MAX_BRIGHTNESS * elapsedMs / (1000.0f * (_config.dimSeconds ? _config.dimSeconds : 1));
    if (_brightness < _dimTarget) {
      _brightness += step;
      if (_brightness >= _dimTarget) _brightness = _dimTarget;
    } else {
      _brightness -= step;
      if (_brightness <= _dimTarget) _brightness = _dimTarget;
    }
    if (_brightness == _dimTarget) _dimming = false;
    retarget(true);
    return;
  }
  if (effect) computeTarget();  // das Ziel bewegt sich, auch waehrend des Ueberblendens
  if (!_fading) {
    if (effect)
      for (int i = 0; i < MAX_SLOTS; i++) _current[i] = _to[i];
    return;
  }
  _fadeElapsed += elapsedMs;
  const bool done = _fadeElapsed >= _config.fadeMs;
  for (int i = 0; i < MAX_SLOTS; i++)
    _current[i] = done ? _to[i] : _from[i] + (_to[i] - _from[i]) * _fadeElapsed / _config.fadeMs;
  _fading = !done;
}

int Light::componentAt(int slot) const {
  static const uint8_t ORDER[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
  if (_config.type == DIMMER || slot == 3) return slot;
  return ORDER[_config.order < 6 ? _config.order : 0][slot];
}

void Light::write(uint8_t *slots) const {
  if (!addressValid()) return;
  for (int i = 0; i < slotCount(); i++) slots[_config.start - 1 + i] = toByte(_current[componentAt(i)]);
}

void Light::preview(const uint8_t *slots, uint8_t rgb[3]) const {
  rgb[0] = rgb[1] = rgb[2] = 0;
  if (!addressValid()) return;
  uint8_t value[MAX_SLOTS] = {0};
  for (int i = 0; i < slotCount(); i++) value[componentAt(i)] = slots[_config.start - 1 + i];
  if (_config.type == DIMMER) {
    value[3] = value[0];
    value[0] = 0;
  }
  float mixed[3], max = 255;
  for (int i = 0; i < 3; i++) {
    mixed[i] = value[i] + WARM_WHITE[i] * value[3] / 255;
    if (mixed[i] > max) max = mixed[i];
  }
  for (int i = 0; i < 3; i++) rgb[i] = toByte(mixed[i] * 255 / max);  // Farbton bleibt erhalten
}

uint8_t Light::brightness() const { return _on ? toByte(_brightness) : 0; }

void Light::color(uint8_t rgbw[4]) const {
  for (int i = 0; i < MAX_SLOTS; i++) rgbw[i] = _on ? toByte(_hue[i] * _brightness / 255.0f) : 0;
}

void Light::computeTarget() {
  const bool effect = _effect.type() != Effect::NONE;
  for (int i = 0; i < MAX_SLOTS; i++) _to[i] = _on ? (effect ? _effect.levels()[i] : _hue[i]) * _brightness / 255.0f : 0;
}

void Light::retarget(bool immediate) {
  for (int i = 0; i < MAX_SLOTS; i++) _from[i] = _current[i];
  computeTarget();
  _fadeElapsed = 0;
  _fading = !immediate && _config.fadeMs > 0;
  if (!_fading)
    for (int i = 0; i < MAX_SLOTS; i++) _current[i] = _to[i];
}
