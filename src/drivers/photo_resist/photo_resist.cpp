#include "./photo_resist.h"

#include <Arduino.h>

#include "config.h"

namespace PhotoResist {

static bool s_isDark = false;
static bool s_isReady = false;
static unsigned long s_photoResistTimer = 0;
static uint16_t s_photoResistThreshold = PHOTO_RESIST_THRESHOLD;

void update() {
  const unsigned long now = millis();

  if (now - s_photoResistTimer < PHOTO_RESIST_CHECK_INTERVAL_MS) {
    return;
  }

  s_photoResistTimer = now;

  const uint16_t photoValue = static_cast<uint16_t>(analogRead(PHOTO_RESIST_PIN));

  // Гистерезис сохраняет исходное состояние до уверенного пересечения порога.
  if (s_isDark) {
    if (photoValue > s_photoResistThreshold + PHOTO_RESIST_HYSTERESIS) {
      s_isDark = false;
    }
  } else if (photoValue <= s_photoResistThreshold) {
    s_isDark = true;
  }

  s_isReady = true;

#if DEBUG
  Serial.print(F("photo="));
  Serial.print(photoValue);
  Serial.print(F(" isDark="));
  Serial.println(s_isDark ? 1 : 0);
#endif
}

bool isDark() {
  return s_isDark;
}

bool isReady() {
  return s_isReady;
}

uint16_t getThreshold() {
  return s_photoResistThreshold;
}

void setThreshold(uint16_t threshold) {
  if (threshold < PHOTO_RESIST_THRESHOLD_MIN) {
    s_photoResistThreshold = PHOTO_RESIST_THRESHOLD_MIN;
  } else if (threshold > PHOTO_RESIST_THRESHOLD_MAX) {
    s_photoResistThreshold = PHOTO_RESIST_THRESHOLD_MAX;
  } else {
    const uint16_t rangeOffset = static_cast<uint16_t>(threshold - PHOTO_RESIST_THRESHOLD_MIN);
    s_photoResistThreshold = static_cast<uint16_t>(
        PHOTO_RESIST_THRESHOLD_MIN + ((rangeOffset / PHOTO_RESIST_THRESHOLD_STEP) * PHOTO_RESIST_THRESHOLD_STEP));
  }
}

}  // namespace PhotoResist
