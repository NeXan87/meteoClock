#include <Arduino.h>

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
#include "logic/settings_state/settings_state.h"
#include "ui/time_set/time_set.h"
#include "ui/ui/ui.h"

void setup() {
#if DEBUG
  // инициализация серийного порта для отладки
  Serial.begin(SERIAL_BAUD);
#endif

#if (CO2_SENSOR == 1)
  MHZ19::init();
#endif
  BME280::init();
  RainForecast::init();
  LED::init();
  LCD::init();
  RTC::init();
  PlotData::init();
  SettingsState::init();
}

void loop() {
  Button::update();
  UI::update();
  TimeSet::update();
  RTC::update();
  BME280::update();
  RainForecast::update();
  PlotData::update();
  PhotoResist::update();
  LEDController::update();
  Backlight::update();
  MainDisplay::update();
}
