#pragma once
#include <Arduino.h>

// Sendet ein DMX512-Universum fortlaufend in einem eigenen Task.
namespace DmxOutput {
constexpr uint16_t SLOTS = 512;

bool begin(uint8_t txPin, uint8_t dirPin);
// Uebernimmt die ersten count Slots; die uebrigen behalten ihren Wert.
void setSlots(const uint8_t *data, uint16_t count);
void clear();
}  // namespace DmxOutput
