#include "utils/light_sensor/light_sensor.h"

#include <Arduino.h>

#include "config.h"

namespace LightSensor {

static bool s_isDark = false;
static bool s_isReady = false;
static unsigned long s_brightTimer = 0;

static void checkBrightness() {
  const int photoValue = analogRead(PHOTO);

  // Гистерезис сохраняет исходное состояние до уверенного пересечения порога.
  if (s_isDark) {
    if (photoValue > BRIGHT_THRESHOLD + BRIGHT_HYSTERESYS) {
      s_isDark = false;
    }
  } else if (photoValue < BRIGHT_THRESHOLD - BRIGHT_HYSTERESYS) {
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

}  // namespace LightSensor