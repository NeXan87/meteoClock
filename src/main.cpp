#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/main_display/main_display.h"
#include "drivers/bme280/bme280.h"
#include "drivers/button/button.h"
#include "drivers/lcd/lcd.h"
#include "drivers/led/led.h"
#include "drivers/mhz19/mhz19.h"
#include "drivers/photo_resist/photo_resist.h"
#include "drivers/rtc/rtc.h"
#include "logic/led_controller/led_controller.h"
#include "logic/plot_data/plot_data.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "ui/clock_settings/clock_settings.h"
#include "ui/time_set/time_set.h"
#include "ui/ui/ui.h"

// таймеры
static unsigned long sensorsTimer = 0;
static unsigned long plotTimer = 0;
static unsigned long clockTimer = 0;

void setup() {
  // инициализация серийного порта для отладки
  Serial.begin(SERIAL_BAUD);

#if (CO2_SENSOR == 1)
  MHZ19::init();
#endif
  BME280::init();
  RainForecast::initRainForecast();
  LED::init();
  LCD::init();
  RTC::init();
  PlotData::initPlotData();
  UI::init();

  sensorsTimer = millis();
  plotTimer = millis();
  clockTimer = millis();
}

void loop() {
  unsigned long now = millis();

  // тик часов — не чаще, чем раз в CLOCK_TICK_INTERVAL_MS
  if (now - clockTimer >= CLOCK_TICK_INTERVAL_MS) {
    clockTimer = now;
    RTC::tick();
  }
  Button::tick();
  UI::tick();
  TimeSet::updateTimeSet();

  if (now - sensorsTimer >= SENS_TIME) {
    sensorsTimer = now;
    BME280::update();
  }
  RainForecast::updateRainForecast();
  PlotData::updatePlotData();

  PhotoResist::update();
  LEDController::update();
  Backlight::update();

  if (UI::currentMode() == static_cast<uint8_t>(UI::Mode::Clock)) {
#if (CO2_SENSOR == 1)
    const int co2 = MHZ19::getCO2();
#else
    const int co2 = 0;
#endif
    UI::MainDisplayMode displayMode = ClockSettings::getMainDisplayMode();
#if (CO2_SENSOR == 1)
    const bool isCo2Warming = co2 < 0;
    // Пока датчик CO2 прогревается, полноэкранный режим CO2 не показываем — вместо него часы.
    if (isCo2Warming && displayMode == UI::MainDisplayMode::CO2) {
      displayMode = UI::MainDisplayMode::Time;
    }
#endif
    const float temperature = BME280::getTemp();
    const uint8_t seconds = static_cast<uint8_t>(RTC::getSeconds());
    MainDisplay::draw(temperature, static_cast<int>(BME280::getHumidity()), static_cast<int>(BME280::getPres()), co2,
                      RainForecast::getRainForecast(), RTC::getHours(), RTC::getMinutes(), displayMode,
                      ClockSettings::isBigDigitsEnabled(), seconds);
  }
}
