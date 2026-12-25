#include "./backlight.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/lcd/lcd.h"
#include "utils/light_sensor/light_sensor.h"

namespace Backlight {

static uint8_t s_dayBacklight = BRIGHT_DAY_DEFAULT;
static uint8_t s_nightBacklight = LCD_BRIGHT_NIGHT_DEFAULT;
static uint8_t s_currentPwm = 0;
static uint8_t s_transitionStartPwm = 0;
static uint8_t s_targetPwm = 0;
static unsigned long s_transitionStartMs = 0;
static bool s_isInitialized = false;

static uint8_t percentToPwm(uint8_t percent) {
  return static_cast<uint8_t>((static_cast<uint16_t>(percent) * BRIGHT_PWM_MAX) / BRIGHT_PERCENT_MAX);
}

void update() {
  const uint8_t percent = LightSensor::isDark() ? s_nightBacklight : s_dayBacklight;
  const uint8_t targetPwm = percentToPwm(percent);
  const unsigned long now = millis();

  if (!s_isInitialized) {
    s_currentPwm = targetPwm;
    s_targetPwm = targetPwm;
    s_isInitialized = true;
    LCD::setBacklight(s_currentPwm);
    return;
  }

  if (targetPwm != s_targetPwm) {
    s_transitionStartPwm = s_currentPwm;
    s_targetPwm = targetPwm;
    s_transitionStartMs = now;
  }

  const unsigned long elapsedMs = now - s_transitionStartMs;
  if (elapsedMs >= LCD_BACKLIGHT_TRANSITION_MS) {
    s_currentPwm = s_targetPwm;
  } else if (s_transitionStartPwm < s_targetPwm) {
    const uint16_t range = static_cast<uint16_t>(s_targetPwm - s_transitionStartPwm);
    s_currentPwm = static_cast<uint8_t>(s_transitionStartPwm + ((range * elapsedMs) / LCD_BACKLIGHT_TRANSITION_MS));
  } else if (s_transitionStartPwm > s_targetPwm) {
    const uint16_t range = static_cast<uint16_t>(s_transitionStartPwm - s_targetPwm);
    s_currentPwm = static_cast<uint8_t>(s_transitionStartPwm - ((range * elapsedMs) / LCD_BACKLIGHT_TRANSITION_MS));
  }

  LCD::setBacklight(s_currentPwm);
}

void set(uint8_t percent, bool isNight) {
  percent = constrain(percent, LCD_BRIGHT_PERCENT_MIN, BRIGHT_PERCENT_MAX);
  percent = static_cast<uint8_t>((percent / BRIGHT_PERCENT_STEP) * BRIGHT_PERCENT_STEP);
  if (isNight) {
    s_nightBacklight = percent;
  } else {
    s_dayBacklight = percent;
  }
}

uint8_t get(bool isNight) {
  return isNight ? s_nightBacklight : s_dayBacklight;
}

}  // namespace Backlight