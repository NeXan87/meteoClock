#include "utils/light_sensor/light_sensor.h"

#include <Arduino.h>

#include "config.h"

namespace LightSensor {

static bool s_isDark = false;
static bool s_isReady = false;
static unsigned long s_brightTimer = 0;
static uint16_t s_brightThreshold = BRIGHT_THRESHOLD;

static void checkBrightness() {
  const int photoValue = analogRead(PHOTO);

  // Гистерезис сохраняет исходное состояние до уверенного пересечения порога.
  if (s_isDark) {
    if (photoValue > static_cast<int>(s_brightThreshold) + BRIGHT_HYSTERESYS) {
      s_isDark = false;
    }
  } else if (photoValue <= static_cast<int>(s_brightThreshold)) {
    s_isDark = true;
  }
  s_isReady = true;

  if (DEBUG) {
    Serial.print("photo=");
    Serial.print(photoValue);
    Serial.print(" isDark=");
    Serial.println(s_isDark ? 1 : 0);
  }
}

void update() {
  const unsigned long now = millis();
  if (now - s_brightTimer >= LIGHT_SENSOR_CHECK_INTERVAL_MS) {
    s_brightTimer = now;
    checkBrightness();
  }
}

bool isDark() {
  return s_isDark;
}

bool isReady() {
  return s_isReady;
}

uint16_t getBrightThreshold() {
  return s_brightThreshold;
}

void setBrightThreshold(uint16_t threshold) {
  if (threshold < BRIGHT_THRESHOLD_MIN) {
    s_brightThreshold = BRIGHT_THRESHOLD_MIN;
  } else if (threshold > BRIGHT_THRESHOLD_MAX) {
    s_brightThreshold = BRIGHT_THRESHOLD_MAX;
  } else {
    const uint16_t rangeOffset = static_cast<uint16_t>(threshold - BRIGHT_THRESHOLD_MIN);
    s_brightThreshold =
        static_cast<uint16_t>(BRIGHT_THRESHOLD_MIN + ((rangeOffset / BRIGHT_THRESHOLD_STEP) * BRIGHT_THRESHOLD_STEP));
  }
}

}  // namespace LightSensor