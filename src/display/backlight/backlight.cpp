#include "./backlight.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/lcd/lcd.h"
#include "utils/light_sensor/light_sensor.h"

namespace Backlight {

static uint8_t s_dayBacklight = BRIGHT_DAY_DEFAULT;
static uint8_t s_nightBacklight = LCD_BRIGHT_NIGHT_DEFAULT;

void apply() {
  const uint8_t percent = LightSensor::isDark() ? s_nightBacklight : s_dayBacklight;
  static uint8_t s_previousPercent = 0;
  static bool s_isBacklightApplied = false;
  if (!s_isBacklightApplied || percent != s_previousPercent) {
    const uint8_t pwm =
        static_cast<uint8_t>((static_cast<uint16_t>(percent) * BRIGHT_PWM_MAX) / BRIGHT_PERCENT_MAX);
    LCD::setBacklight(pwm);
    s_previousPercent = percent;
    s_isBacklightApplied = true;
  }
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