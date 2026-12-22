#include "ui/clock_settings/clock_settings.h"

#include <EEPROM.h>

#include "config.h"
#include "display/custom_chars/custom_chars.h"
#include "display/display/display.h"
#include "drivers/lcd/lcd.h"
#include "logic/led_controller/led_controller.h"
#include "ui/time_set/time_set.h"

namespace ClockSettings {

static uint16_t s_maxOnData = DEFAULT_MAX_ONDATA;
static uint16_t s_visibleData = DEFAULT_VIS_ONDATA;
static UI::MainDisplayMode s_mainDisplayMode = UI::MainDisplayMode::Time;
static bool s_isBigDigitsEnabled = false;
static uint8_t s_podMode = 1;
static uint8_t s_previousPodMode = 255;
static UI::Mode s_previousMode = UI::Mode::Menu;

static void drawIndicatorMode() {
  LCD::print("PE");
  LCD::write(RUS.ZH);
  LCD::print(".");
  LCD::write(RUS.I);
  LCD::print("H");
  LCD::write(RUS.D);
  LCD::write(RUS.I);
  LCD::print("KATOPA");
}

static void drawLcdBrightness() {
  LCD::write(RUS.YA);
  LCD::print("PK.");
  LCD::write(RUS.E);
  LCD::print("KPAHA");
}

static void drawLedBrightness() {
  LCD::write(RUS.YA);
  LCD::print("PK.");
  LCD::write(RUS.I);
  LCD::print("H");
  LCD::write(RUS.D);
  LCD::write(RUS.I);
  LCD::print("KATOPA");
}

static void drawMenu(UI::Mode mode) {
  if (s_previousMode != mode || s_previousPodMode != s_podMode) {
    Display::clear();
    s_previousPodMode = s_podMode;
    s_previousMode = mode;
  }

  if (mode == UI::Mode::Menu) {
    LCD::setCursor(0, 0);
    LCD::print("HACTPO");
    LCD::write(RUS.J);
    LCD::print("K");
    LCD::write(RUS.I);
    LCD::print(s_podMode >= 6 && s_podMode <= 17 ? " " : ":");

    LCD::setCursor(0, 1);
    switch (s_podMode) {
    case 1:
      LCD::print("COXPAH");
      LCD::write(RUS.I);
      LCD::print("T");
      LCD::write(RUS.sft);
      break;
    case 2:
      LCD::print("B");
      LCD::write(RUS.Y);
      LCD::print("XO");
      LCD::write(RUS.D);
      break;
    case 3:
      drawLedBrightness();
      break;
    case 4:
      drawLcdBrightness();
      break;
    case 5:
      drawIndicatorMode();
      break;
    case TIME_SET_MENU_PODMODE:
      LCD::print("BPEM");
      LCD::write(RUS.YA);
      LCD::print(" / ");
      LCD::write(RUS.D);
      LCD::print("ATA");
      break;
    default:
      break;
    }

    if (s_podMode >= 6 && s_podMode <= 17) {
      LCD::setCursor(10, 0);
      LCD::write(RUS.G);
      LCD::print("PA");
      LCD::write(RUS.F);
      LCD::write(RUS.I);
      LCD::print("KOB:");

      LCD::setCursor(0, 1);
      if ((3 & (1 << (s_podMode - 6))) != 0) {
        LCD::print("CO2,ppm");
      }
      if ((12 & (1 << (s_podMode - 6))) != 0) {
        LCD::print("B");
        LCD::write(RUS.L);
        LCD::print(",% ");
      }
      if ((48 & (1 << (s_podMode - 6))) != 0) {
        LCD::print("t,");
        LCD::write(239);
        LCD::print("C");
      }
      if ((192 & (1 << (s_podMode - 6))) != 0) {
#if CO2_SENSOR == 1
        LCD::print("p,rain ");
#else
        LCD::print("p,mmPT ");
#endif
      }

      if ((1365 & (1 << (s_podMode - 6))) != 0) {
        LCD::setCursor(9, 1);
        LCD::write(RUS.CH);
        LCD::print("AC:");
      } else {
        LCD::setCursor(9, 1);
        LCD::write(RUS.D);
        LCD::print("EH");
        LCD::write(RUS.sft);
        LCD::print(":");
      }

      if ((getVisibleData() & (1U << (s_podMode - 6))) != 0U) {
        LCD::print("BK");
        LCD::write(RUS.L);
        LCD::print("  ");
      } else {
        LCD::print("OTK");
        LCD::write(RUS.L);
      }
    }
  }

  if (mode == UI::Mode::LED_Mode) {
    LCD::setCursor(0, 0);
    drawIndicatorMode();
    LCD::print(":");
    LCD::setCursor(0, 1);
    switch (s_podMode) {
    case 0:
      LCD::print("CO2   ");
      break;
    case 1:
      LCD::print("B");
      LCD::write(RUS.L);
      LCD::print("A");
      LCD::write(RUS.ZH);
      LCD::print("HOCT");
      LCD::write(RUS.sft);
      break;
    case 2:
      LCD::print("TEM");
      LCD::write(RUS.P);
      LCD::print("EPAT");
      LCD::write(RUS.U);
      LCD::print("PA");
      break;
    case 3:
      LCD::print("OCA");
      LCD::write(RUS.D);
      LCD::print("K");
      LCD::write(RUS.I);
      break;
    case 4:
      LCD::write(RUS.D);
      LCD::print("AB");
      LCD::write(RUS.L);
      LCD::print("EH");
      LCD::write(RUS.I);
      LCD::print("E");
      break;
    default:
      break;
    }
  }

  if (mode == UI::Mode::LED_Bright) {
    LCD::setCursor(0, 0);
    drawLcdBrightness();
    LCD::print(":");
    const uint8_t lcdBright = Display::getBrightness();
    LCD::setCursor(0, 1);
    if (lcdBright == LCD_BRIGHT_AUTO) {
      LCD::print("ABTO   ");
    } else {
      LCD::printInt(static_cast<long>(lcdBright) * 10L);
      LCD::print("%   ");
    }
  }

  if (mode == UI::Mode::LED_Manual) {
    LCD::setCursor(0, 0);
    drawLedBrightness();
    LCD::print(":");
    const uint8_t ledBright = LEDController::getBrightness();
    LCD::setCursor(0, 1);
    if (ledBright == 11) {
      LCD::print("ABTO");
    } else {
      LCD::printInt(static_cast<long>(ledBright) * 10L);
      LCD::print("%");
    }
  }
}

void initClockSettings() {
  if (EEPROM.read(EEPROM_MAGIC_ADDR) != EEPROM_MAGIC_VALUE) {
    return;
  }

  s_maxOnData =
      static_cast<uint16_t>(EEPROM.read(EEPROM_MAX_ONDATA_ADDR) | (EEPROM.read(EEPROM_MAX_ONDATA_ADDR + 1) << 8));
  s_visibleData =
      static_cast<uint16_t>(EEPROM.read(EEPROM_VIS_ONDATA_ADDR) | (EEPROM.read(EEPROM_VIS_ONDATA_ADDR + 1) << 8));
  s_mainDisplayMode = static_cast<UI::MainDisplayMode>(EEPROM.read(EEPROM_MAIN_DISPLAY_ADDR));
  s_isBigDigitsEnabled = EEPROM.read(EEPROM_BIGDIG_ADDR) != 0U;
  LEDController::setBrightness(EEPROM.read(EEPROM_LED_BRIGHT_ADDR));
  Display::setBrightness(EEPROM.read(EEPROM_LCD_BRIGHT_ADDR));
  LEDController::setMode(static_cast<LEDController::LEDBindMode>(EEPROM.read(EEPROM_LED_TYPE_ADDR)));
}

uint16_t getMaxOnData() {
  return s_maxOnData;
}

uint16_t getVisibleData() {
  return s_visibleData;
}

UI::MainDisplayMode getMainDisplayMode() {
  return s_mainDisplayMode;
}

bool isBigDigitsEnabled() {
  return s_isBigDigitsEnabled;
}

void setMainDisplayMode(UI::MainDisplayMode mode) {
  s_mainDisplayMode = mode;
}

void toggleGraphVisibility(uint8_t index) {
  s_visibleData ^= static_cast<uint16_t>(1U << index);
}

void toggleGraphScale(uint8_t index) {
  s_maxOnData ^= static_cast<uint16_t>(1U << index);
}

void toggleBigDigits() {
  s_isBigDigitsEnabled = !s_isBigDigitsEnabled;
  EEPROM.write(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(s_isBigDigitsEnabled));
  EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
}

void saveClockSettings() {
  EEPROM.write(EEPROM_MAX_ONDATA_ADDR, static_cast<uint8_t>(s_maxOnData & 255U));
  EEPROM.write(EEPROM_MAX_ONDATA_ADDR + 1, static_cast<uint8_t>((s_maxOnData >> 8) & 255U));
  EEPROM.write(EEPROM_VIS_ONDATA_ADDR, static_cast<uint8_t>(s_visibleData & 255U));
  EEPROM.write(EEPROM_VIS_ONDATA_ADDR + 1, static_cast<uint8_t>((s_visibleData >> 8) & 255U));
  EEPROM.write(EEPROM_MAIN_DISPLAY_ADDR, static_cast<uint8_t>(s_mainDisplayMode));
  EEPROM.write(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(s_isBigDigitsEnabled));
  EEPROM.write(EEPROM_LED_BRIGHT_ADDR, LEDController::getBrightness());
  EEPROM.write(EEPROM_LCD_BRIGHT_ADDR, Display::getBrightness());
  EEPROM.write(EEPROM_LED_TYPE_ADDR, static_cast<uint8_t>(LEDController::getMode()));
  EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
}

void openMenu() {
  s_podMode = 3;
}

bool handleEvent(Button::Event event, UI::Mode& mode) {
  if (event == Button::Event::NONE) {
    return false;
  }

  if (event == Button::Event::SINGLE) {
    if (mode < UI::Mode::LED_Mode) {
      return false;
    }

    if (mode == UI::Mode::LED_Bright) {
      const uint8_t currentBrightness = Display::getBrightness();
      const uint8_t nextBrightness =
          currentBrightness == LCD_BRIGHT_AUTO ? LCD_BRIGHT_LEVEL_MIN : currentBrightness + 1U;
      Display::setBrightness(nextBrightness);
      s_podMode = nextBrightness;
      return true;
    }

    ++s_podMode;
    switch (mode) {
    case UI::Mode::LED_Mode:
      if (s_podMode >= LED_BIND_MODE_COUNT) {
        s_podMode = 0;
      }
      LEDController::setMode(static_cast<LEDController::LEDBindMode>(s_podMode));
      break;
    case UI::Mode::LED_Manual:
      if (s_podMode > LED_PRESET_MAX) {
        s_podMode = 0;
      }
      LEDController::setBrightness(s_podMode);
      break;
    case UI::Mode::Menu:
      if (s_podMode > MENU_PODMODE_MAX) {
        s_podMode = 1;
      }
      break;
    default:
      break;
    }
    return true;
  }

  if (event == Button::Event::DOUBLE) {
    if (mode > UI::Mode::Clock && mode <= UI::Mode::Sensor8) {
      toggleGraphScale(static_cast<uint8_t>(mode) - 1U);
      return true;
    }
    if (mode == UI::Mode::Clock) {
      if (getMainDisplayMode() >= UI::MainDisplayMode::Humidity) {
        setMainDisplayMode(UI::MainDisplayMode::Time);
      } else {
        setMainDisplayMode(static_cast<UI::MainDisplayMode>(static_cast<uint8_t>(getMainDisplayMode()) + 1U));
      }
#if (CO2_SENSOR == 0)
      if (getMainDisplayMode() == UI::MainDisplayMode::CO2) {
        setMainDisplayMode(static_cast<UI::MainDisplayMode>(static_cast<uint8_t>(getMainDisplayMode()) + 1U));
      }
#endif
      return true;
    }
    if (mode >= UI::Mode::LED_Mode) {
      s_podMode = 1;
      return true;
    }
    return false;
  }

  if (event != Button::Event::HOLD) {
    return false;
  }

  if (mode == UI::Mode::Clock) {
    toggleBigDigits();
    return true;
  }
  if (mode < UI::Mode::LED_Mode) {
    return false;
  }

  switch (mode) {
  case UI::Mode::LED_Mode:
  case UI::Mode::LED_Bright:
  case UI::Mode::LED_Manual:
    mode = UI::Mode::Menu;
    s_podMode = 1;
    break;
  case UI::Mode::Menu:
    if (s_podMode == TIME_SET_MENU_PODMODE) {
      TimeSet::startTimeSet();
      mode = UI::Mode::TimeSet;
    } else if (s_podMode == 2 || s_podMode == 1) {
      mode = UI::Mode::Clock;
    }
    if (s_podMode >= 3 && s_podMode <= 5) {
      mode = static_cast<UI::Mode>(255 - s_podMode + 2);
    }
    if (s_podMode >= 6 && s_podMode <= 17) {
      toggleGraphVisibility(static_cast<uint8_t>(s_podMode - 6));
    }
    if (s_podMode == 1) {
      saveClockSettings();
    }
    if (s_podMode < 6) {
      s_podMode = 1;
    }
    break;
  default:
    mode = UI::Mode::Clock;
    break;
  }
  return true;
}

void draw(UI::Mode mode) {
  drawMenu(mode);
}

}  // namespace ClockSettings