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
static UI::MenuMode s_menuItem = UI::MenuMode::LedBright;                             // выбранный пункт меню
static LEDController::LEDBindMode s_indicatorItem = LEDController::LEDBindMode::CO2;  // выбранный режим индикатора
static UI::Mode s_previousMode = UI::Mode::Menu;
static uint8_t s_previousItem = 0xFF;  // пункт/уровень на экране при последней очистке; 0xFF — заведомо не совпадает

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

/// Возвращает пункт/уровень, отображаемый на текущем сервисном экране, для отслеживания смены содержимого.
static uint8_t currentScreenItem(UI::Mode mode) {
  uint8_t item = 0;
  switch (mode) {
  case UI::Mode::Menu:
    item = static_cast<uint8_t>(s_menuItem);
    break;
  case UI::Mode::LED_Mode:
    item = static_cast<uint8_t>(s_indicatorItem);
    break;
  case UI::Mode::LED_Bright:
    item = Display::getBrightness();
    break;
  case UI::Mode::LED_Manual:
    item = LEDController::getBrightness();
    break;
  default:
    break;
  }
  return item;
}

static void drawMenu(UI::Mode mode) {
  const uint8_t currentItem = currentScreenItem(mode);
  if (s_previousMode != mode || s_previousItem != currentItem) {
    Display::clear();
    s_previousItem = currentItem;
    s_previousMode = mode;
  }

  if (mode == UI::Mode::Menu) {
    const bool isGraphItem = s_menuItem >= UI::MenuMode::GraphCO2Hour && s_menuItem <= UI::MenuMode::GraphPressDay;
    LCD::setCursor(0, 0);
    LCD::print("HACTPO");
    LCD::write(RUS.J);
    LCD::print("K");
    LCD::write(RUS.I);
    LCD::print(isGraphItem ? " " : ":");

    LCD::setCursor(0, 1);
    switch (s_menuItem) {
    case UI::MenuMode::Save:
      LCD::print("COXPAH");
      LCD::write(RUS.I);
      LCD::print("T");
      LCD::write(RUS.sft);
      break;
    case UI::MenuMode::Exit:
      LCD::print("B");
      LCD::write(RUS.Y);
      LCD::print("XO");
      LCD::write(RUS.D);
      break;
    case UI::MenuMode::LedBright:
      drawLedBrightness();
      break;
    case UI::MenuMode::LcdBright:
      drawLcdBrightness();
      break;
    case UI::MenuMode::IndicatorMode:
      drawIndicatorMode();
      break;
    case UI::MenuMode::TimeDate:
      LCD::print("BPEM");
      LCD::write(RUS.YA);
      LCD::print(" / ");
      LCD::write(RUS.D);
      LCD::print("ATA");
      break;
    default:
      break;
    }

    if (isGraphItem) {
      const uint8_t graphIndex = static_cast<uint8_t>(s_menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);
      const bool isCo2Graph = s_menuItem >= UI::MenuMode::GraphCO2Hour && s_menuItem <= UI::MenuMode::GraphCO2Day;
      const bool isHumGraph = s_menuItem >= UI::MenuMode::GraphHumHour && s_menuItem <= UI::MenuMode::GraphHumDay;
      const bool isTempGraph = s_menuItem >= UI::MenuMode::GraphTempHour && s_menuItem <= UI::MenuMode::GraphTempDay;
      const bool isPressGraph = s_menuItem >= UI::MenuMode::GraphPressHour && s_menuItem <= UI::MenuMode::GraphPressDay;
      const bool isHourGraph = (graphIndex & 1U) == 0U;

      LCD::setCursor(10, 0);
      LCD::write(RUS.G);
      LCD::print("PA");
      LCD::write(RUS.F);
      LCD::write(RUS.I);
      LCD::print("KOB:");

      LCD::setCursor(0, 1);
      if (isCo2Graph) {
        LCD::print("CO2,ppm");
      }
      if (isHumGraph) {
        LCD::print("B");
        LCD::write(RUS.L);
        LCD::print(",% ");
      }
      if (isTempGraph) {
        LCD::print("t,");
        LCD::write(239);
        LCD::print("C");
      }
      if (isPressGraph) {
#if CO2_SENSOR == 1
        LCD::print("p,rain ");
#else
        LCD::print("p,mmPT ");
#endif
      }

      if (isHourGraph) {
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

      if ((getVisibleData() & (1U << graphIndex)) != 0U) {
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
    switch (s_indicatorItem) {
    case LEDController::LEDBindMode::CO2:
      LCD::print("CO2   ");
      break;
    case LEDController::LEDBindMode::Humidity:
      LCD::print("B");
      LCD::write(RUS.L);
      LCD::print("A");
      LCD::write(RUS.ZH);
      LCD::print("HOCT");
      LCD::write(RUS.sft);
      break;
    case LEDController::LEDBindMode::Temperature:
      LCD::print("TEM");
      LCD::write(RUS.P);
      LCD::print("EPAT");
      LCD::write(RUS.U);
      LCD::print("PA");
      break;
    case LEDController::LEDBindMode::Rain:
      LCD::print("OCA");
      LCD::write(RUS.D);
      LCD::print("K");
      LCD::write(RUS.I);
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
    if (ledBright == LED_BRIGHT_AUTO) {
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
  s_menuItem = UI::MenuMode::LedBright;  // меню открывается на пункте «Ярк. индикатора»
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
      return true;
    }

    if (mode == UI::Mode::LED_Manual) {
      const uint8_t currentBrightness = LEDController::getBrightness();
      const uint8_t nextBrightness = currentBrightness == LED_BRIGHT_AUTO ? LED_BRIGHT_MIN : currentBrightness + 1U;
      LEDController::setBrightness(nextBrightness);
      return true;
    }

    if (mode == UI::Mode::LED_Mode) {
      s_indicatorItem = static_cast<LEDController::LEDBindMode>(static_cast<uint8_t>(s_indicatorItem) + 1U);
      if (s_indicatorItem > LEDController::LEDBindMode::Rain) {
        s_indicatorItem = LEDController::LEDBindMode::CO2;
      }
      LEDController::setMode(s_indicatorItem);
      return true;
    }

    // mode == UI::Mode::Menu: переход к следующему пункту, после «время/дата» — заворот к «сохранить»
    s_menuItem = static_cast<UI::MenuMode>(static_cast<uint8_t>(s_menuItem) + 1U);
    if (s_menuItem > UI::MenuMode::TimeDate) {
      s_menuItem = UI::MenuMode::Save;
    }
    return true;
  }

  if (event == Button::Event::DOUBLE) {
    if (mode > UI::Mode::Clock && mode <= UI::Mode::GraphPressDay) {
      toggleGraphScale(static_cast<uint8_t>(mode) - static_cast<uint8_t>(UI::Mode::GraphCO2Hour));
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
      if (mode == UI::Mode::Menu) {
        s_menuItem = UI::MenuMode::Save;  // двойной клик возвращает к пункту сохранения
      } else if (mode == UI::Mode::LED_Mode) {
        s_indicatorItem = LEDController::getMode();  // подсветить актуальный режим индикатора
      }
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

  switch (mode) {
  case UI::Mode::LED_Mode:
  case UI::Mode::LED_Bright:
  case UI::Mode::LED_Manual:
    mode = UI::Mode::Menu;
    s_menuItem = UI::MenuMode::Save;  // выход в меню на пункт сохранения
    break;
  case UI::Mode::Menu: {
    const bool isLeaveItem = s_menuItem == UI::MenuMode::Exit || s_menuItem == UI::MenuMode::Save;
    const bool isGraphItem = s_menuItem >= UI::MenuMode::GraphCO2Hour && s_menuItem <= UI::MenuMode::GraphPressDay;
    if (s_menuItem == UI::MenuMode::TimeDate) {
      TimeSet::startTimeSet();
      mode = UI::Mode::TimeSet;
    } else if (isLeaveItem) {
      mode = UI::Mode::Clock;
    }
    if (s_menuItem == UI::MenuMode::LedBright) {
      mode = UI::Mode::LED_Manual;
    }
    if (s_menuItem == UI::MenuMode::LcdBright) {
      mode = UI::Mode::LED_Bright;
    }
    if (s_menuItem == UI::MenuMode::IndicatorMode) {
      mode = UI::Mode::LED_Mode;
      s_indicatorItem = LEDController::getMode();  // открыть экран на актуальном режиме индикатора
    }
    if (isGraphItem) {
      toggleGraphVisibility(static_cast<uint8_t>(s_menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour));
    }
    if (s_menuItem == UI::MenuMode::Save) {
      saveClockSettings();
    }
    break;
  }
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