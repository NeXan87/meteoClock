#include "./display_mode.h"

#include "config.h"
#include "drivers/mhz19/mhz19.h"
#include "logic/settings_state/settings_state.h"

namespace {
UI::MainDisplayMode nextMode(UI::MainDisplayMode mode) {
  switch (mode) {
  case UI::MainDisplayMode::Time:
    return UI::MainDisplayMode::Temperature;
  case UI::MainDisplayMode::Temperature:
    return UI::MainDisplayMode::Humidity;
  case UI::MainDisplayMode::Humidity:
    return UI::MainDisplayMode::Pressure;
  case UI::MainDisplayMode::Pressure:
    return UI::MainDisplayMode::CO2;
  default:
    return UI::MainDisplayMode::Time;
  }
}
}  // namespace

void DisplayMode::cycleMainDisplayMode() {
  const UI::MainDisplayMode currentDisplayMode = SettingsState::getMainDisplayMode();
  UI::MainDisplayMode nextDisplayMode = nextMode(currentDisplayMode);
#if (CO2_SENSOR == 1)
  const int co2Value = MHZ19::getCO2();
#else
  const int co2Value = -1;
#endif
  const bool isCo2Unavailable = co2Value < 0;
  if (isCo2Unavailable && nextDisplayMode == UI::MainDisplayMode::CO2) {
    nextDisplayMode = UI::MainDisplayMode::Time;
  }
  SettingsState::setMainDisplayMode(nextDisplayMode);
}
