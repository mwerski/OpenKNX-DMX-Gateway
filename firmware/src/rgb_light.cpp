#include "rgb_light.h"

namespace {
constexpr float MIN_BRIGHTNESS = 1;
constexpr float MAX_BRIGHTNESS = 255;

uint8_t toByte(float value) {
  return value <= 0 ? 0 : value >= 255 ? 255 : static_cast<uint8_t>(value + 0.5f);
}
}  // namespace

void RgbLight::switchTo(bool on) {
  _dimming = false;
  if (on && !_on && _config.onFull) _brightness = MAX_BRIGHTNESS;
  _on = on;
  retarget(false);
}

void RgbLight::setBrightness(uint8_t value) {
  _dimming = false;
  _on = value > 0;
  if (_on) _brightness = value;
  retarget(false);
}

void RgbLight::setColor(uint8_t r, uint8_t g, uint8_t b) {
  _dimming = false;
  uint8_t max = r > g ? r : g;
  if (b > max) max = b;
  _on = max > 0;
  if (_on) {
    const uint8_t rgb[3] = {r, g, b};
    for (int i = 0; i < 3; i++) _hue[i] = toByte(rgb[i] * 255.0f / max);
    _brightness = max;
  }
  retarget(false);
}

void RgbLight::dim(bool up, uint8_t stepCode) {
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

void RgbLight::offNow() {
  _dimming = false;
  _on = false;
  retarget(true);
}

void RgbLight::tick(uint32_t elapsedMs) {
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
  if (!_fading) return;
  _fadeElapsed += elapsedMs;
  const bool done = _fadeElapsed >= _config.fadeMs;
  for (int i = 0; i < 3; i++)
    _current[i] = done ? _to[i] : _from[i] + (_to[i] - _from[i]) * _fadeElapsed / _config.fadeMs;
  _fading = !done;
}

void RgbLight::write(uint8_t *slots) const {
  static const uint8_t ORDER[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
  if (_config.start < 1 || _config.start > 510) return;
  const uint8_t *order = ORDER[_config.order < 6 ? _config.order : 0];
  for (int i = 0; i < 3; i++) slots[_config.start - 1 + i] = toByte(_current[order[i]]);
}

uint8_t RgbLight::brightness() const { return _on ? toByte(_brightness) : 0; }

void RgbLight::color(uint8_t rgb[3]) const {
  for (int i = 0; i < 3; i++) rgb[i] = _on ? toByte(_hue[i] * _brightness / 255.0f) : 0;
}

void RgbLight::retarget(bool immediate) {
  for (int i = 0; i < 3; i++) {
    _from[i] = _current[i];
    _to[i] = _on ? _hue[i] * _brightness / 255.0f : 0;
  }
  _fadeElapsed = 0;
  _fading = !immediate && _config.fadeMs > 0;
  if (!_fading)
    for (int i = 0; i < 3; i++) _current[i] = _to[i];
}
