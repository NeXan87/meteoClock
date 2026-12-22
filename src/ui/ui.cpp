#include "ui/ui.h"

#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"
#include "display/display.h"
#include "drivers/button.h"
#include "drivers/rtc.h"
#include "led/led-controller.h"
#include "ui/enums.h"
#include "ui/plot_display/plot_display.h"
#include "ui/time_set/time_set.h"

namespace UI {

static Mode mode = Mode::Clock;
static uint8_t podMode = 1;
static MainDisplayMode mainDisplayMode = MainDisplayMode::Time;
static bool isBigDigitsEnabled = false;
static bool timeSetBlinkState = false;

// маски отображения и масштабирования
static int MAX_ONDATA = DEFAULT_MAX_ONDATA;
static int VIS_ONDATA = DEFAULT_VIS_ONDATA;

uint8_t currentMode() {
  return static_cast<uint8_t>(mode);
}

int getMaxOnData() {
  return MAX_ONDATA;
}
int getVisOnData() {
  return VIS_ONDATA;
}

uint8_t getMode0Scr() {
  return static_cast<uint8_t>(mainDisplayMode);
}
bool isBigDigits() {
  return isBigDigitsEnabled;
}

void init() {
  // прочитать сохранённые настройки из EEPROM
  if (EEPROM.read(EEPROM_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    MAX_ONDATA = EEPROM.read(EEPROM_MAX_ONDATA_ADDR) | (EEPROM.read(EEPROM_MAX_ONDATA_ADDR + 1) << 8);
    VIS_ONDATA = EEPROM.read(EEPROM_VIS_ONDATA_ADDR) | (EEPROM.read(EEPROM_VIS_ONDATA_ADDR + 1) << 8);
    mainDisplayMode = static_cast<MainDisplayMode>(EEPROM.read(EEPROM_MAIN_DISPLAY_ADDR));
    isBigDigitsEnabled = (EEPROM.read(EEPROM_BIGDIG_ADDR) != 0U);
    // яркость и режим светодиода
    LEDController::setBrightness(EEPROM.read(EEPROM_LED_BRIGHT_ADDR));
    LEDController::setMode(static_cast<UI::LEDBindMode>(EEPROM.read(EEPROM_LED_TYPE_ADDR)));
  }
}

void tick() {
  const Button::Event event = Button::getEvent();

  if (mode == Mode::TimeSet) {
    if (!TimeSet::isTimeSetActive()) {
      mode = Mode::Clock;
      Display::clear();
      Display::resetState();
      Display::drawSensors();
      return;
    }

    TimeSet::handleTimeSetEvent(event);
    if (!TimeSet::isTimeSetActive()) {
      mode = Mode::Clock;
      Display::clear();
      Display::resetState();
      Display::drawSensors();
      return;
    }

    const bool blinkOn = RTC::isDotOn();
    if (event != Button::Event::NONE || blinkOn != timeSetBlinkState) {
      const TimeSet::TimeSetValues values = TimeSet::getTimeSetValues();
      Display::drawTimeDate(values, TimeSet::getTimeSetField(), blinkOn);
      timeSetBlinkState = blinkOn;
    }
    return;
  }

  bool isChanged = false;
  if (event == Button::Event::SINGLE) {
    if (mode >= Mode::LED_Mode) {
      podMode++;
      switch (mode) {
      case Mode::LED_Mode:
        if (podMode >= LED_BIND_MODE_COUNT) {
          podMode = 0;
        }
        LEDController::setMode(static_cast<UI::LEDBindMode>(podMode));
        isChanged = true;
        break;
      case Mode::LED_Bright:
        if (podMode > LED_PRESET_MAX) {
          podMode = 0;
        }
        LEDController::setBrightness(podMode);
        isChanged = true;
        break;
      case Mode::LED_Manual:
        if (podMode > LED_PRESET_MAX) {
          podMode = 0;
        }
        LEDController::setBrightness(podMode);
        isChanged = true;
        break;
      case Mode::Menu:
        if (podMode > MENU_PODMODE_MAX) {
          podMode = 1;
        }
        isChanged = true;
        break;
      default:
        break;
      }
    } else {
      do {
        mode = static_cast<Mode>(static_cast<uint8_t>(mode) + 1);
        if (mode > Mode::Sensor8) {
          mode = Mode::Clock;
        }
#if (CO2_SENSOR == 0)
        if (mode == Mode::Sensor1)
          mode = Mode::Sensor3;
#endif
      } while (((VIS_ONDATA & (1 << (static_cast<uint8_t>(mode) - 1))) == 0) && (mode > Mode::Clock));
      isChanged = true;
    }
  }
  if (event == Button::Event::DOUBLE) {
    if (mode > Mode::Clock && mode <= Mode::Sensor8) {
      MAX_ONDATA ^= (1 << (static_cast<uint8_t>(mode) - 1));
    } else if (mode == Mode::Clock) {
      if (mainDisplayMode >= MainDisplayMode::Humidity) {
        mainDisplayMode = MainDisplayMode::Time;
      } else {
        mainDisplayMode = static_cast<MainDisplayMode>(static_cast<uint8_t>(mainDisplayMode) + 1);
      }
#if (CO2_SENSOR == 0)
      if (mainDisplayMode == MainDisplayMode::CO2)
        mainDisplayMode = static_cast<MainDisplayMode>(static_cast<uint8_t>(mainDisplayMode) + 1);
#endif
    } else if (mode >= Mode::LED_Mode) {
      podMode = 1;
    }
    isChanged = true;
  }
  if (event == Button::Event::TRIPLE && mode == Mode::Clock) {
    mode = Mode::Menu;
    podMode = 3;
    isChanged = true;
  }
  if (event == Button::Event::HOLD) {
    switch (static_cast<Mode>(mode)) {
    case Mode::Clock:
      isBigDigitsEnabled = !isBigDigitsEnabled;
      // сохранить флаг больших цифр в EEPROM
      EEPROM.write(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(isBigDigitsEnabled));
      EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
      break;
    case Mode::LED_Mode:
      mode = Mode::Menu;
      podMode = 1;
      break;
    case Mode::LED_Bright:
      mode = Mode::Menu;
      podMode = 1;
      break;
    case Mode::LED_Manual:
      mode = Mode::Menu;
      podMode = 1;
      break;
    case Mode::Menu:
      if (podMode == TIME_SET_MENU_PODMODE) {
        TimeSet::startTimeSet();
        mode = Mode::TimeSet;
        timeSetBlinkState = false;
      } else if (podMode == 2 || podMode == 1) {
        mode = Mode::Clock;
      }
      if (podMode >= 3 && podMode <= 5) {
        mode = static_cast<Mode>(255 - podMode + 2);
      }
      if (podMode >= 6 && podMode <= 17) {
        VIS_ONDATA ^= (1 << (podMode - 6));
      }
      if (podMode == 1) {
        // сохранить настройки массива и экрана
        EEPROM.write(EEPROM_MAX_ONDATA_ADDR, static_cast<uint8_t>(MAX_ONDATA & 255));
        EEPROM.write(EEPROM_MAX_ONDATA_ADDR + 1, static_cast<uint8_t>((MAX_ONDATA >> 8) & 255));
        EEPROM.write(EEPROM_VIS_ONDATA_ADDR, static_cast<uint8_t>(VIS_ONDATA & 255));
        EEPROM.write(EEPROM_VIS_ONDATA_ADDR + 1, static_cast<uint8_t>((VIS_ONDATA >> 8) & 255));
        EEPROM.write(EEPROM_MAIN_DISPLAY_ADDR, static_cast<uint8_t>(mainDisplayMode));
        EEPROM.write(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(isBigDigitsEnabled));
        // яркость и режим светодиода
        EEPROM.write(EEPROM_LED_BRIGHT_ADDR, LEDController::getBrightness());
        EEPROM.write(EEPROM_LED_TYPE_ADDR, static_cast<uint8_t>(LEDController::getMode()));
        EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
      }
      if (podMode < 6) {
        podMode = 1;
      }
      break;
    default:
      mode = Mode::Clock;
    }
    isChanged = true;
  }

  if (isChanged) {
    // когда режим изменился, перерисовываем экран через модуль Display
    if (mode == Mode::Clock) {
      Display::clear();
      Display::resetState();  // сбросить состояние для полной перерисовки
      Display::drawSensors();
    } else if (mode == Mode::TimeSet) {
      Display::clear();
      const TimeSet::TimeSetValues values = TimeSet::getTimeSetValues();
      timeSetBlinkState = RTC::isDotOn();
      Display::drawTimeDate(values, TimeSet::getTimeSetField(), timeSetBlinkState);
    } else if (mode <= Mode::Sensor8) {
      PlotDisplay::redrawPlotDisplay(static_cast<uint8_t>(mode));
    } else {
      // меню и настройки
      Display::drawMenu(static_cast<uint8_t>(mode), podMode, VIS_ONDATA);
    }
  } else if (mode >= Mode::LED_Mode) {
    // в режиме меню перерисовываем при каждом tick для обновления значений
    Display::drawMenu(static_cast<uint8_t>(mode), podMode, VIS_ONDATA);
  }
}

}  // namespace UI
