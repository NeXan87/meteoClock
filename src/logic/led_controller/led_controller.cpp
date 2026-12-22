#include "logic/led_controller/led_controller.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280/bme280.h"
#include "drivers/led/led.h"
#include "drivers/mhz19/mhz19.h"
#include "logic/rain_forecast/rain_forecast.h"

namespace LEDController {

// Состояние контроллера.
static uint8_t s_brightness = LED_BRIGHT_MIN;  // 0..10 - ручная яркость.
static bool s_isAutoBrightness = true;         // true = авто, false = ручная.
static LEDBindMode s_bindMode = LEDBindMode::CO2;
static uint8_t s_ledOn = 0;
static bool s_isBlinking = false;
static unsigned long s_lastBlink = 0;
static AlertStatus s_alertStatus = AlertStatus::Normal;

// Состояние гистерезиса автояркости.
static bool s_isDark = false;
static unsigned long s_brightTimer = 0;

// Цвет для ручного режима.
static bool s_isManualColor = false;
static uint8_t s_manualR = 0;
static uint8_t s_manualG = 0;
static uint8_t s_manualB = 0;

/**
 * Проверка яркости по фоторезистору.
 * Вызывается каждые LED_BRIGHT_CHECK_INTERVAL_MS.
 */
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

  if (s_isAutoBrightness) {
    if (s_isDark) {
#if (LED_MODE == 0)
      s_ledOn = LED_BRIGHT_MIN;
#else
      s_ledOn = 255 - LED_BRIGHT_MIN;
#endif
    } else {
#if (LED_MODE == 0)
      s_ledOn = LED_BRIGHT_MAX;
#else
      s_ledOn = 255 - LED_BRIGHT_MAX;
#endif
    }
  }
  // В ручном режиме s_ledOn устанавливается в setBrightness().

  if (DEBUG) {
    Serial.print("photo=");
    Serial.print(photoValue);
    Serial.print(" isDark=");
    Serial.print(s_isDark ? 1 : 0);
    Serial.print(" ledOn=");
    Serial.println(s_ledOn);
  }
}

/**
 * Рассчитывает цвет на основе текущего режима и показаний датчиков.
 */
static void calculateColor(uint8_t& r, uint8_t& g, uint8_t& b) {
  r = 0;
  g = 0;
  b = 0;

  if (s_isManualColor) {
    r = s_manualR;
    g = s_manualG;
    b = s_manualB;
    return;
  }

  int value = 0;
  switch (s_bindMode) {
  case LEDBindMode::CO2:
#if (CO2_SENSOR == 1)
    value = MHZ19::getCO2();
#else
    value = 0;
#endif
    break;
  case LEDBindMode::Humidity:
    value = static_cast<int>(BME280::getHumidity());
    break;
  case LEDBindMode::Temperature:
    value = static_cast<int>(BME280::getTemp());
    break;
  case LEDBindMode::Rain:
    value = RainForecast::getRainForecast();
    break;
  }

  if (s_bindMode == LEDBindMode::CO2) {
    if (value < NORM_CO2) {
      g = s_ledOn;
      s_alertStatus = AlertStatus::Normal;
    } else if (value < MAX_CO2) {
      b = s_ledOn;
      s_alertStatus = AlertStatus::Warning;
    } else {
      r = s_ledOn;
      s_alertStatus = AlertStatus::Critical;
    }

    if (value >= BLINK_LED_CO2) {
      if (millis() - s_lastBlink > LED_BLINK_INTERVAL_MS) {
        s_isBlinking = !s_isBlinking;
        s_lastBlink = millis();
      }
      if (s_isBlinking) {
        s_alertStatus = AlertStatus::Blinking;
      }
    }
  }
  // TODO: добавить логику для других режимов (Temperature, Humidity, Rain).
}

void update() {
  const unsigned long now = millis();
  if (now - s_brightTimer >= LED_BRIGHT_CHECK_INTERVAL_MS) {
    s_brightTimer = now;
    checkBrightness();
  }

  if (DEBUG) {
    Serial.print("LED update: brightness=");
    Serial.print(s_brightness);
    Serial.print(" ledOn=");
    Serial.println(s_ledOn);
  }

  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  calculateColor(r, g, b);

  if (s_isBlinking || s_alertStatus == AlertStatus::Blinking) {
    LED::setRawColor(0, 0, 0);
  } else {
    LED::setRawColor(r, g, b);
  }
}

void setMode(LEDBindMode mode) {
  s_bindMode = mode;
  s_isManualColor = false;
}

void setBrightness(uint8_t brightness) {
  if (brightness == LED_BRIGHT_AUTO) {
    s_isAutoBrightness = true;
  } else {
    s_isAutoBrightness = false;
    s_brightness = brightness;
    // Расчёт ledOn для ручного режима.
    s_ledOn = static_cast<uint8_t>(brightness * brightness * 2.5);
  }
}

uint8_t getBrightness() {
  return s_isAutoBrightness ? LED_BRIGHT_AUTO : s_brightness;
}

bool isDark() {
  return s_isDark;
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

}  // namespace LEDController