#include "helpers.h"

uint8_t transitionValue(uint8_t start, uint8_t target, unsigned long startMs, unsigned long now,
                        unsigned long durationMs) {
  const unsigned long elapsedMs = now - startMs;
  if (elapsedMs >= durationMs) {
    return target;
  }
  if (start < target) {
    const uint16_t range = static_cast<uint16_t>(target - start);
    return static_cast<uint8_t>(start + ((range * elapsedMs) / durationMs));
  }
  if (start > target) {
    const uint16_t range = static_cast<uint16_t>(start - target);
    return static_cast<uint8_t>(start - ((range * elapsedMs) / durationMs));
  }
  return target;
}

int clamp(int value, int min, int max) {
  if (value > max) {
    value = max;
  }
  if (value < min) {
    value = min;
  }
  return value;
}
