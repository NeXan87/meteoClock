#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/display/display.h"
#include "drivers/bme280/bme280.h"
#include "drivers/button/button.h"
#include "drivers/lcd/lcd.h"
#include "drivers/led/led.h"
#include "drivers/mhz19/mhz19.h"
#include "drivers/rtc/rtc.h"
#include "logic/led_controller/led_controller.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "logic/plot_data/plot_data.h"
#include "ui/clock_settings/clock_settings.h"
#include "display/main/main.h"
#include "ui/time_set/time_set.h"
#include "ui/ui/ui.h"
#include "drivers/photo_resist/photo_resist.h"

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
    Display::createCustomChars();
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
        const float temperature = BME280::getTemp();
        const uint8_t seconds = static_cast<uint8_t>(RTC::getSeconds());
        MainDisplay::draw(temperature, static_cast<int>(BME280::getHumidity()),
                          static_cast<int>(BME280::getPres()), co2,
                           RainForecast::getRainForecast(), RTC::getHours(), RTC::getMinutes(),
                          ClockSettings::getMainDisplayMode(), ClockSettings::isBigDigitsEnabled(), seconds);
    }
}
