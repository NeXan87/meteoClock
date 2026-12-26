#include "./main_display.h"

#include "config.h"

#include "display/clock/clock.h"
#include "display/custom_chars/custom_chars.h"
#include "display/second_dots/second_dots.h"
#include "display/side_values/side_values.h"
#include "drivers/bme280/bme280.h"
#include "drivers/mhz19/mhz19.h"
#include "drivers/rtc/rtc.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "logic/settings_state/settings_state.h"
#include "ui/ui/ui.h"

namespace MainDisplay {

namespace {
// Кэш разметки главного экрана: определяет необходимость полной перерисовки.
struct DisplayState {
  uint8_t mode = 255;
  bool isBigDigits = false;
  bool isInitialized = false;
};

DisplayState s_previousState;
}  // namespace

void resetState() {
  s_previousState = DisplayState();
  SideValues::resetState();
  ClockDisplay::resetState();
  SecondDots::resetState();
}

void draw(int16_t temperature, uint8_t humidity, int pressure, int co2, uint8_t rain, uint8_t hours, uint8_t minutes,
          UI::MainDisplayMode mode, bool isBigDigits, uint8_t seconds) {
  const bool isForceRedraw = !s_previousState.isInitialized || s_previousState.mode != static_cast<uint8_t>(mode) ||
                             s_previousState.isBigDigits != isBigDigits;

  if (isForceRedraw) {
    CustomChars::loadDigitChars(isBigDigits);
    s_previousState = DisplayState();
    SideValues::resetState();
    ClockDisplay::resetState();
    SecondDots::resetState();
  }

  SideValues::draw(temperature, humidity, pressure, co2, rain, mode, isBigDigits, isForceRedraw);
  ClockDisplay::draw(hours, minutes, mode, isBigDigits);
  SecondDots::draw(mode, isBigDigits, seconds);
  s_previousState.mode = static_cast<uint8_t>(mode);
  s_previousState.isBigDigits = isBigDigits;
  s_previousState.isInitialized = true;
}

void update() {
  const bool isClockMode = UI::currentMode() == static_cast<uint8_t>(UI::Mode::Clock);
  if (!isClockMode) {
    return;
  }

#if (CO2_SENSOR == 1)
  const int co2 = MHZ19::getCO2();
#else
  const int co2 = 0;
#endif
  UI::MainDisplayMode displayMode = SettingsState::getMainDisplayMode();
#if (CO2_SENSOR == 1)
  const bool isCo2Warming = co2 < 0;
  // Пока датчик CO2 прогревается, полноэкранный режим CO2 не показываем — вместо него часы.
  const bool isCo2WarmupInFullScreen = isCo2Warming && displayMode == UI::MainDisplayMode::CO2;
  if (isCo2WarmupInFullScreen) {
    displayMode = UI::MainDisplayMode::Time;
  }
#endif

  const int16_t temperature = BME280::getTemp();
  const uint8_t humidity = BME280::getHumidity();
  const int pressure = BME280::getPresMmHg();
  const int rainValue = RainForecast::getRainForecast();
  const int hoursValue = RTC::getHours();
  const int minutesValue = RTC::getMinutes();
  const bool isBigDigits = SettingsState::isBigDigitsEnabled();
  const uint8_t seconds = static_cast<uint8_t>(RTC::getSeconds());
  const uint8_t rain = static_cast<uint8_t>(rainValue);
  const uint8_t hours = static_cast<uint8_t>(hoursValue);
  const uint8_t minutes = static_cast<uint8_t>(minutesValue);
  draw(temperature, humidity, pressure, co2, rain, hours, minutes, displayMode, isBigDigits, seconds);
}

}  // namespace MainDisplay
