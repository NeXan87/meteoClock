#include "./led_controller.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280/bme280.h"
#include "drivers/led/led.h"
#include "drivers/mhz19/mhz19.h"
#include "drivers/photo_resist/photo_resist.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "utils/helpers.h"

namespace LEDController {

// Состояние контроллера.
static uint8_t s_dayBright = BRIGHT_DAY_DEFAULT;
static uint8_t s_nightBright = LED_BRIGHT_NIGHT_DEFAULT;
static LEDBindMode s_bindMode = LEDBindMode::CO2;
static uint8_t s_ledOn = 0;
static uint8_t s_transitionStartBrightness = 0;
static uint8_t s_targetBrightness = 0;
static unsigned long s_transitionStartMs = 0;
static bool s_isBrightnessInitialized = false;
static bool s_isPreview = false;       // предпросмотр в меню: LED принудительно включён
static bool s_previewIsNight = false;  // какая яркость показывается в предпросмотре
static bool s_isBlinking = false;
static unsigned long s_lastBlink = 0;
static uint8_t s_blinkBrightness = BRIGHT_PWM_MAX;
static uint8_t s_blinkTransitionStartBrightness = BRIGHT_PWM_MAX;
static uint8_t s_blinkTargetBrightness = BRIGHT_PWM_MAX;
static AlertStatus s_alertStatus = AlertStatus::Normal;

// Цвет для ручного режима.
static bool s_isManualColor = false;
static bool s_isCalibrationBlink = false;
static CalibrationColor s_calibrationColor = CalibrationColor::Blue;
static uint8_t s_manualR = 0;
static uint8_t s_manualG = 0;
static uint8_t s_manualB = 0;

enum class LedColor : uint8_t { Red, Green, Blue, Orange };
enum class CriticalDirection : uint8_t { Below, Above };
enum class NormalRange : uint8_t { Below, LowerInclusiveUpperExclusive, LowerExclusiveUpperInclusive };

static void setLedColor(uint8_t& r, uint8_t& g, uint8_t& b, LedColor color, AlertStatus status) {
  // Оранжевый — красный канал на полную яркость плюс доля зелёного (LED_ORANGE_GREEN_NUM/DEN).
  const bool isRedChannelOn = color == LedColor::Red || color == LedColor::Orange;
  const bool isOrange = color == LedColor::Orange;
  r = isRedChannelOn ? s_ledOn : 0;
  g = color == LedColor::Green ? s_ledOn : 0;
  b = color == LedColor::Blue ? s_ledOn : 0;
  if (isOrange) {
    g = static_cast<uint8_t>((static_cast<uint16_t>(s_ledOn) * LED_ORANGE_GREEN_NUM) / LED_ORANGE_GREEN_DEN);
  }
  s_alertStatus = status;
}

static void updateBrightness() {
  const bool isDark = s_isPreview ? s_previewIsNight : PhotoResist::isDark();
  const uint8_t percent = isDark ? s_nightBright : s_dayBright;
  const uint8_t targetBrightness =
      static_cast<uint8_t>((static_cast<uint16_t>(percent) * BRIGHT_PWM_MAX) / BRIGHT_PERCENT_MAX);
  const unsigned long now = millis();

  if (!s_isBrightnessInitialized) {
    s_ledOn = targetBrightness;
    s_targetBrightness = targetBrightness;
    s_isBrightnessInitialized = true;
    return;
  }

  if (targetBrightness != s_targetBrightness) {
    s_transitionStartBrightness = s_ledOn;
    s_targetBrightness = targetBrightness;
    s_transitionStartMs = now;
  }

  s_ledOn =
      transitionValue(s_transitionStartBrightness, s_targetBrightness, s_transitionStartMs, now, BRIGHT_TRANSITION_MS);
}

static void setRangeColor(uint8_t& r, uint8_t& g, uint8_t& b, int16_t value, int16_t criticalThreshold,
                          int16_t normalMin, int16_t normalMax, CriticalDirection direction, NormalRange normalRange,
                          LedColor warningColor) {
  const bool isCritical = (direction == CriticalDirection::Below && value <= criticalThreshold) ||
                          (direction == CriticalDirection::Above && value >= criticalThreshold);
  const bool isNormal =
      (normalRange == NormalRange::Below && value < normalMin) ||
      (normalRange == NormalRange::LowerInclusiveUpperExclusive && value >= normalMin && value < normalMax) ||
      (normalRange == NormalRange::LowerExclusiveUpperInclusive && value > normalMin && value <= normalMax);
  if (isCritical) {
    setLedColor(r, g, b, LedColor::Red, AlertStatus::Critical);
  } else if (isNormal) {
    setLedColor(r, g, b, LedColor::Green, AlertStatus::Normal);
  } else {
    setLedColor(r, g, b, warningColor, AlertStatus::Warning);
  }
}

// Датчик BME280 не отвечает — светодиод полностью гасится, без цвета и мигания.
static void setLedOffColor(uint8_t& r, uint8_t& g, uint8_t& b) {
  r = 0;
  g = 0;
  b = 0;
  s_isBlinking = false;
  s_alertStatus = AlertStatus::Normal;
}

/**
 * Рассчитывает цвет на основе текущего режима и показаний датчиков.
 */
static void calculateColor(uint8_t& r, uint8_t& g, uint8_t& b) {
  r = 0;
  g = 0;
  b = 0;

  if (s_isCalibrationBlink) {
    r = s_calibrationColor == CalibrationColor::Red ? s_ledOn : 0;
    g = s_calibrationColor == CalibrationColor::Green ? s_ledOn : 0;
    b = s_calibrationColor == CalibrationColor::Blue ? s_ledOn : 0;
    const unsigned long now = millis();
    if (now - s_lastBlink >= LED_BLINK_INTERVAL_MS) {
      s_isBlinking = !s_isBlinking;
      s_lastBlink = now;
      s_blinkTransitionStartBrightness = s_blinkBrightness;
      s_blinkTargetBrightness = s_isBlinking ? 0 : BRIGHT_PWM_MAX;
    }
    s_blinkBrightness = transitionValue(s_blinkTransitionStartBrightness, s_blinkTargetBrightness, s_lastBlink, now,
                                        BRIGHT_TRANSITION_MS);
    s_alertStatus = s_isBlinking ? AlertStatus::Blinking : AlertStatus::Normal;
    return;
  }

  if (s_isManualColor) {
    r = static_cast<uint8_t>((static_cast<uint16_t>(s_manualR) * s_ledOn) / BRIGHT_PWM_MAX);
    g = static_cast<uint8_t>((static_cast<uint16_t>(s_manualG) * s_ledOn) / BRIGHT_PWM_MAX);
    b = static_cast<uint8_t>((static_cast<uint16_t>(s_manualB) * s_ledOn) / BRIGHT_PWM_MAX);
    s_isBlinking = false;
    s_alertStatus = AlertStatus::Normal;
    return;
  }

  bool isBlinkThreshold = false;
  switch (s_bindMode) {
  case LEDBindMode::CO2: {
#if (CO2_SENSOR == 1)
    // Сначала getCO2(): опрос датчика должен идти и во время прогрева, иначе
    // статус никогда не выйдет из WARMUP.
    const int value = MHZ19::getCO2();
    const MHZ19::SensorStatus status = MHZ19::getStatus();
    if (status != MHZ19::SensorStatus::OK) {
      // Датчик CO2 прогревается или недоступен — светодиод выключен.
      setLedOffColor(r, g, b);
      break;
    }
    setRangeColor(r, g, b, static_cast<int16_t>(value), MAX_CO2, NORM_CO2, MAX_CO2, CriticalDirection::Above,
                  NormalRange::Below, LedColor::Orange);
    isBlinkThreshold = value >= BLINK_LED_CO2;
#else
    setLedColor(r, g, b, LedColor::Green, AlertStatus::Normal);
#endif
    break;
  }
  case LEDBindMode::Humidity: {
    if (!BME280::isReady()) {
      setLedOffColor(r, g, b);
      break;
    }
    const int16_t value = BME280::getHumidity();
    isBlinkThreshold = value <= BLINK_LED_HUM;
    setRangeColor(r, g, b, value, MIN_HUM, NORM_HUM, MAX_HUM, CriticalDirection::Below,
                  NormalRange::LowerExclusiveUpperInclusive, LedColor::Blue);
    break;
  }
  case LEDBindMode::Temperature: {
    if (!BME280::isReady()) {
      setLedOffColor(r, g, b);
      break;
    }
    // Десятые доли °C приводим к целым градусам — пороги в config.h заданы целыми.
    const int16_t value = static_cast<int16_t>(BME280::getTemp() / 10);
    isBlinkThreshold = value >= BLINK_LED_TEMP;
    setRangeColor(r, g, b, value, MAX_TEMP, MIN_TEMP, NORM_TEMP, CriticalDirection::Above,
                  NormalRange::LowerInclusiveUpperExclusive, LedColor::Blue);
    break;
  }
  case LEDBindMode::Rain: {
    const int value = RainForecast::getRainForecast();
    const bool isRainLikely = value >= RAIN_FORECAST_RAIN_MIN;
    const bool isRainUnlikely = value <= RAIN_FORECAST_SETTLED_MAX;
    if (isRainLikely) {
      setLedColor(r, g, b, LedColor::Red, AlertStatus::Warning);
    } else if (isRainUnlikely) {
      setLedColor(r, g, b, LedColor::Green, AlertStatus::Normal);
    } else {
      setLedColor(r, g, b, LedColor::Blue, AlertStatus::Warning);
    }
    break;
  }
  }

  if (isBlinkThreshold) {
    const unsigned long now = millis();
    if (now - s_lastBlink > LED_BLINK_INTERVAL_MS) {
      s_isBlinking = !s_isBlinking;
      s_lastBlink = now;
      s_blinkTransitionStartBrightness = s_blinkBrightness;
      s_blinkTargetBrightness = s_isBlinking ? 0 : BRIGHT_PWM_MAX;
    }
    s_blinkBrightness = transitionValue(s_blinkTransitionStartBrightness, s_blinkTargetBrightness, s_lastBlink, now,
                                        BRIGHT_TRANSITION_MS);
    if (s_isBlinking) {
      s_alertStatus = AlertStatus::Blinking;
    }
  } else {
    s_isBlinking = false;
    s_blinkBrightness = BRIGHT_PWM_MAX;
    s_blinkTransitionStartBrightness = BRIGHT_PWM_MAX;
    s_blinkTargetBrightness = BRIGHT_PWM_MAX;
  }
}

void update() {
  updateBrightness();

#if DEBUG
  Serial.print(F("LED update: brightness="));
  Serial.print(s_dayBright);
  Serial.print(F(" ledOn="));
  Serial.println(s_ledOn);
#endif

  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  calculateColor(r, g, b);

  r = static_cast<uint8_t>((static_cast<uint16_t>(r) * s_blinkBrightness) / BRIGHT_PWM_MAX);
  g = static_cast<uint8_t>((static_cast<uint16_t>(g) * s_blinkBrightness) / BRIGHT_PWM_MAX);
  b = static_cast<uint8_t>((static_cast<uint16_t>(b) * s_blinkBrightness) / BRIGHT_PWM_MAX);
  if (s_isPreview && r == 0 && g == 0 && b == 0) {
    // В предпросмотре светодиод горит принудительно, даже если датчик «выключил» его.
    g = s_ledOn;
  }
  LED::setRawColor(r, g, b);
}

void setMode(LEDBindMode mode) {
  s_bindMode = mode;
  s_isManualColor = false;
}

void setBrightness(uint8_t brightness, bool isNight) {
  if (brightness > BRIGHT_PERCENT_MAX) {
    brightness = BRIGHT_PERCENT_MAX;
  }
  brightness = static_cast<uint8_t>((brightness / BRIGHT_PERCENT_STEP) * BRIGHT_PERCENT_STEP);
  if (isNight) {
    s_nightBright = brightness;
  } else {
    s_dayBright = brightness;
  }
}

uint8_t getBrightness(bool isNight) {
  return isNight ? s_nightBright : s_dayBright;
}

void setPreview(bool isActive, bool isNight) {
  s_isPreview = isActive;
  s_previewIsNight = isNight;
}

LEDBindMode getMode() {
  return s_bindMode;
}

AlertStatus getAlertStatus() {
  return s_alertStatus;
}

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  s_isManualColor = true;
  s_manualR = r;
  s_manualG = g;
  s_manualB = b;
}

void setCalibrationBlink(CalibrationColor color) {
  const bool isNewBlink = !s_isCalibrationBlink || color != s_calibrationColor;
  s_isCalibrationBlink = true;
  s_isManualColor = false;
  s_calibrationColor = color;
  if (isNewBlink) {
    s_isBlinking = false;
    s_blinkBrightness = BRIGHT_PWM_MAX;
    s_blinkTransitionStartBrightness = BRIGHT_PWM_MAX;
    s_blinkTargetBrightness = BRIGHT_PWM_MAX;
    s_lastBlink = millis();
  }
}

void stopCalibrationBlink() {
  s_isCalibrationBlink = false;
  s_isBlinking = false;
  s_blinkBrightness = BRIGHT_PWM_MAX;
  s_blinkTransitionStartBrightness = BRIGHT_PWM_MAX;
  s_blinkTargetBrightness = BRIGHT_PWM_MAX;
}

}  // namespace LEDController
