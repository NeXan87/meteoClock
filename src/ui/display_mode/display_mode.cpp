#include "./display_mode.h"

#include "config.h"
#include "drivers/mhz19/mhz19.h"
#include "logic/settings_state/settings_state.h"

void DisplayMode::cycleMainDisplayMode() {
  const UI::MainDisplayMode currentDisplayMode = SettingsState::getMainDisplayMode();
  const bool isLastSensorMode = currentDisplayMode >= UI::MainDisplayMode::Humidity;
  UI::MainDisplayMode nextDisplayMode =
      isLastSensorMode ? UI::MainDisplayMode::Time
                       : static_cast<UI::MainDisplayMode>(static_cast<uint8_t>(currentDisplayMode) + 1U);
#if (CO2_SENSOR == 1)
  const int co2Value = MHZ19::getCO2();
#else
  const int co2Value = -1;
#endif
  const bool isCo2Unavailable = co2Value < 0;
  while (isCo2Unavailable && nextDisplayMode == UI::MainDisplayMode::CO2) {
    const bool isNextLastSensorMode = nextDisplayMode >= UI::MainDisplayMode::Humidity;
    nextDisplayMode = isNextLastSensorMode
                          ? UI::MainDisplayMode::Time
                          : static_cast<UI::MainDisplayMode>(static_cast<uint8_t>(nextDisplayMode) + 1U);
  }
  SettingsState::setMainDisplayMode(nextDisplayMode);
}
