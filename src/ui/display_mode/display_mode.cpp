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
  const MHZ19::SensorStatus co2Status = MHZ19::getStatus();
  const bool isCo2Unavailable = co2Status != MHZ19::SensorStatus::OK;
#else
  const bool isCo2Unavailable = true;
#endif
  if (isCo2Unavailable && nextDisplayMode == UI::MainDisplayMode::CO2) {
    nextDisplayMode = UI::MainDisplayMode::Time;
  }
  SettingsState::setMainDisplayMode(nextDisplayMode);
}
