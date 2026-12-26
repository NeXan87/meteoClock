#include "./clock_settings_menu.h"

#include <Arduino.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/rus_chars/rus_chars.h"
#include "drivers/lcd/lcd.h"
#include "logic/led_controller/led_controller.h"

namespace ClockSettingsMenu {

// === ВСПОМОГАТЕЛЬНЫЕ ПРОВЕРКИ ===

static bool isNightItem(UI::MenuMode menuItem) {
  return menuItem == UI::MenuMode::LedBrightNight || menuItem == UI::MenuMode::LcdBrightNight;
}

static bool isLedItem(UI::MenuMode menuItem) {
  return menuItem == UI::MenuMode::LedBrightDay || menuItem == UI::MenuMode::LedBrightNight;
}

static uint8_t getBrightnessValue(UI::MenuMode menuItem) {
  const bool isNight = isNightItem(menuItem);
  return isLedItem(menuItem) ? LEDController::getBrightness(isNight) : Backlight::get(isNight);
}

/// Возвращает пункт меню графика по его индексу в маске видимости.
static UI::MenuMode getGraphItemByIndex(uint8_t graphIndex) {
  return static_cast<UI::MenuMode>(static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour) + graphIndex);
}

// === ФРАГМЕНТЫ ПОДПИСЕЙ ===

static void drawLedName() {
  LCD::printF("CBETO");
  LCD::write(RUS::D);
  LCD::write(RUS::I);
  LCD::printF("O");
  LCD::write(RUS::D);
}

static void drawLedMode() {
  LCD::printF("PE");
  LCD::write(RUS::ZH);
  LCD::write(RUS::I);
  LCD::printF("M ");
  drawLedName();
  LCD::printF("A");
}

static void drawLcdBrightness() {
  LCD::write(RUS::YA);
  LCD::printF("PK.");
  LCD::write(RUS::E);
  LCD::printF("KPAHA");
}

static void drawAltitudeLabel(bool isWithColon) {
  LCD::printF("B");
  LCD::write(RUS::Y);
  LCD::printF("COTA HA");
  LCD::write(RUS::D);
  LCD::printF(" ");
  LCD::write(RUS::U);
  LCD::printF("P. MOP");
  LCD::write(RUS::YA);
  if (isWithColon) {
    LCD::printF(":");
  }
}

static void drawLedBrightness() {
  LCD::write(RUS::YA);
  LCD::printF("PK.");
  drawLedName();
  LCD::printF("A");
}

static void drawNightModeLabel(bool isWithColon) {
  LCD::printF("HO");
  LCD::write(RUS::CH);
  LCD::printF("HO");
  LCD::write(RUS::J);
  LCD::printF(" PE");
  LCD::write(RUS::ZH);
  LCD::write(RUS::I);
  LCD::printF("M");
  if (isWithColon) {
    LCD::printF(":");
  }
}

static void drawDayNightLabel(UI::MenuMode menuItem) {
  if (isNightItem(menuItem)) {
    LCD::printF("HO");
    LCD::write(RUS::CH);
    LCD::write(RUS::sft);
  } else {
    LCD::write(RUS::D);
    LCD::printF("EH");
    LCD::write(RUS::sft);
  }
}

// «СБРОС»
static void drawResetWord() {
  LCD::printF("C");
  LCD::write(RUS::B);
  LCD::printF("POC");
}

// «СБРОС НАСТРОЕК»
static void drawResetSettingsLabel() {
  drawResetWord();
  LCD::printF(" HACTPOEK");
}

// Экран редактора видимости графиков.

// «ВЛАЖН.»
static void drawHumidityName() {
  LCD::printF("B");
  LCD::write(RUS::L);
  LCD::printF("A");
  LCD::write(RUS::ZH);
  LCD::printF("H.");
}

// «ОСАДКИ»
static void drawRainName() {
  LCD::printF("OCA");
  LCD::write(RUS::D);
  LCD::printF("K");
  LCD::write(RUS::I);
}

// «ЧАС»
static void drawHourWord() {
  LCD::write(RUS::CH);
  LCD::printF("AC");
}

// «ДЕНЬ»
static void drawDayWord() {
  LCD::write(RUS::D);
  LCD::printF("EH");
  LCD::write(RUS::sft);
}

// «ГРАФИК: <ДАТЧИК> <ЧАС|ДЕНЬ>» — название датчика и период редактируемого графика.
static void drawGraphName(UI::MenuMode graphItem) {
  if (graphItem <= UI::MenuMode::GraphCO2Day) {
    LCD::printF("CO2");
  } else if (graphItem <= UI::MenuMode::GraphHumDay) {
    drawHumidityName();
  } else if (graphItem <= UI::MenuMode::GraphTempDay) {
    LCD::printF("TEM");
    LCD::write(RUS::P);
    LCD::printF(".");
  } else if (graphItem == UI::MenuMode::GraphRainDay) {
    drawRainName();
  } else {
    LCD::write(RUS::D);
    LCD::printF("AB");
    LCD::write(RUS::L);
    LCD::printF(".");
  }
}

/// true, если пункт маски относится к часовому графику (чётные индексы до осадков).
static bool isHourGraphIndex(uint8_t graphIndex) {
  return graphIndex < static_cast<uint8_t>(UI::MenuMode::GraphRainDay) && (graphIndex & 1U) == 0U;
}

// Период графика: «ЧАС» или «ДЕНЬ».
static void drawGraphPeriodLabel(uint8_t graphIndex) {
  if (isHourGraphIndex(graphIndex)) {
    drawHourWord();
  } else {
    drawDayWord();
  }
}

// «ВИДИМОСТЬ: ВКЛ|ОТКЛ» для выбранного графика.
static void drawVisibilityLabel(uint16_t visibleData, uint8_t graphIndex) {
  const bool isGraphVisible = (visibleData & (1U << graphIndex)) != 0U;
  if (isGraphVisible) {
    LCD::printF("BK");
    LCD::write(RUS::L);
  } else {
    LCD::printF("OTK");
    LCD::write(RUS::L);
  }
}

void drawGraphVisibility(const ClockSettingsView& view) {
  const UI::MenuMode graphItem = getGraphItemByIndex(view.graphVisibilityIndex);

  LCD::setCursor(0, 0);
  LCD::write(RUS::G);
  LCD::printF("PA");
  LCD::write(RUS::F);
  LCD::write(RUS::I);
  LCD::printF("K: ");
  drawGraphName(graphItem);
  LCD::printF(" ");
  drawGraphPeriodLabel(view.graphVisibilityIndex);

  LCD::setCursor(0, 1);
  LCD::printF("B");
  LCD::write(RUS::I);
  LCD::write(RUS::D);
  LCD::write(RUS::I);
  LCD::printF("MOCT");
  LCD::write(RUS::sft);
  LCD::printF(": ");
  drawVisibilityLabel(view.visibleData, view.graphVisibilityIndex);
}

// === ЭКРАН ПОДТВЕРЖДЕНИЯ СБРОСА ===

// Экран «СБРОС НАСТРОЕК? / СБРОСИТЬ? ДА|НЕТ».
void drawResetConfirm(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawResetSettingsLabel();
  LCD::printF("?");

  LCD::setCursor(0, 1);
  // «СБРОСИТЬ?»
  drawResetWord();
  LCD::printF("I");
  LCD::write(RUS::sft);
  LCD::printF("T? ");
  if (view.isResetYes) {
    LCD::printF("DA");
  } else {
    LCD::printF("HET");
  }
}

// === ОТРИСОВКА ЭКРАНОВ ===

/// Возвращает индекс графика, отображаемого в текущем режиме (0 — если графика нет).
static uint8_t getCurrentGraphIndex(UI::Mode mode, const ClockSettingsView& view) {
  if (mode == UI::Mode::GraphVisibility) {
    return view.graphVisibilityIndex;
  }
  const bool isGraphMenuItem =
      view.menuItem >= UI::MenuMode::GraphCO2Hour && view.menuItem <= UI::MenuMode::GraphRainDay;
  if (mode == UI::Mode::Menu && isGraphMenuItem) {
    return static_cast<uint8_t>(view.menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);
  }
  return 0;
}

/// true, если текущий режим показывает состояние одного из графиков.
static bool isGraphScreen(UI::Mode mode, const ClockSettingsView& view) {
  const bool isGraphMenuItem =
      view.menuItem >= UI::MenuMode::GraphCO2Hour && view.menuItem <= UI::MenuMode::GraphRainDay;
  return (mode == UI::Mode::Menu && isGraphMenuItem) || mode == UI::Mode::GraphVisibility;
}

/// Подготавливает экран к отрисовке: очищает LCD при смене режима, содержимого экрана или состояния графика.
void beginFrame(UI::Mode mode, uint8_t screenItem, const ClockSettingsView& view) {
  // === ОТСЛЕЖИВАНИЕ СМЕНЫ ЭКРАНА ===
  static UI::Mode s_previousMode = UI::Mode::Menu;
  static uint8_t s_previousItem = 0xFF;  // пункт/уровень на экране при последней очистке; 0xFF — заведомо не совпадает
  static bool s_isPreviousGraphVisible = false;

  const uint8_t graphIndex = getCurrentGraphIndex(mode, view);
  const bool isGraphItem = isGraphScreen(mode, view);
  const bool isGraphVisible = isGraphItem && (view.visibleData & (1U << graphIndex)) != 0U;
  const bool isScreenChanged = s_previousMode != mode || s_previousItem != screenItem ||
                               (isGraphItem && s_isPreviousGraphVisible != isGraphVisible);
  if (isScreenChanged) {
    LCD::clear();
    s_previousItem = screenItem;
    s_previousMode = mode;
    s_isPreviousGraphVisible = isGraphVisible;
  }
}

// Пункты меню: «СОХРАНИТЬ»
static void drawSaveItemLabel() {
  LCD::printF("COXPAH");
  LCD::write(RUS::I);
  LCD::printF("T");
  LCD::write(RUS::sft);
}

// Пункты меню: «ВЫХОД»
static void drawExitItemLabel() {
  LCD::printF("B");
  LCD::write(RUS::Y);
  LCD::printF("XO");
  LCD::write(RUS::D);
}

// Пункты меню: «ВРЕМЯ / ДАТА»
static void drawTimeDateItemLabel() {
  LCD::printF("BPEM");
  LCD::write(RUS::YA);
  LCD::printF(" / ");
  LCD::write(RUS::D);
  LCD::printF("ATA");
}

// Пункты меню: «КОРРЕКЦИЯ ТЕМПЕРАТ.»
static void drawTempOffsetItemLabel() {
  LCD::printF("KOPPEK");
  LCD::write(RUS::TS);
  LCD::write(RUS::I);
  LCD::write(RUS::YA);
  LCD::printF(" TEM");
  LCD::write(RUS::P);
  LCD::printF("EPAT.");
}

// Подпись выбранного пункта меню (вторая строка экрана меню).
static void drawMenuItemLabel(const ClockSettingsView& view) {
  switch (view.menuItem) {
  case UI::MenuMode::Save:
    drawSaveItemLabel();
    break;
  case UI::MenuMode::ResetSettings:
    drawResetSettingsLabel();
    break;
  case UI::MenuMode::Exit:
    drawExitItemLabel();
    break;
  case UI::MenuMode::LedBrightDay:
  case UI::MenuMode::LedBrightNight:
    drawLedBrightness();
    LCD::printF(": ");
    drawDayNightLabel(view.menuItem);
    break;
  case UI::MenuMode::LcdBrightDay:
  case UI::MenuMode::LcdBrightNight:
    drawLcdBrightness();
    LCD::printF(": ");
    drawDayNightLabel(view.menuItem);
    break;
  case UI::MenuMode::LedMode:
    drawLedMode();
    break;
  case UI::MenuMode::BrightThreshold:
    drawNightModeLabel(false);
    break;
  case UI::MenuMode::TimeDate:
    drawTimeDateItemLabel();
    break;
  case UI::MenuMode::Altitude:
    drawAltitudeLabel(false);
    break;
  case UI::MenuMode::TemperatureOffset:
    drawTempOffsetItemLabel();
    break;
  default:
    break;
  }
}

// Единица измерения графика: «CO2,ppm», «ВЛ,%», «t,°C», «p,mmPT», «ОСАДКИ,%».
static void drawGraphUnit(UI::MenuMode graphItem) {
  const bool isCo2Graph = graphItem >= UI::MenuMode::GraphCO2Hour && graphItem <= UI::MenuMode::GraphCO2Day;
  const bool isHumGraph = graphItem >= UI::MenuMode::GraphHumHour && graphItem <= UI::MenuMode::GraphHumDay;
  const bool isTempGraph = graphItem >= UI::MenuMode::GraphTempHour && graphItem <= UI::MenuMode::GraphTempDay;
  const bool isPressGraph = graphItem >= UI::MenuMode::GraphPressHour && graphItem <= UI::MenuMode::GraphPressDay;
  const bool isRainGraph = graphItem == UI::MenuMode::GraphRainDay;
  if (isCo2Graph) {
    LCD::printF("CO2,ppm");
  }
  if (isHumGraph) {
    LCD::printF("B");
    LCD::write(RUS::L);
    LCD::printF(",% ");
  }
  if (isTempGraph) {
    LCD::printF("t,");
    LCD::write(LCD_DEGREE_CHAR);
    LCD::printF("C");
  }
  if (isPressGraph) {
    LCD::printF("p,mmPT ");
  }
  if (isRainGraph) {
    drawRainName();
    LCD::printF(",%");
  }
}

// Дополнение экрана меню для пунктов графиков: «ГРАФКОВ:», единица измерения и период.
static void drawGraphMenuItemExtras(const ClockSettingsView& view, uint8_t graphIndex) {
  const UI::MenuMode graphItem = getGraphItemByIndex(graphIndex);
  const bool isHourGraph = isHourGraphIndex(graphIndex);

  LCD::setCursor(10, 0);
  LCD::write(RUS::G);
  LCD::printF("PA");
  LCD::write(RUS::F);
  LCD::write(RUS::I);
  LCD::printF("KOB:");

  LCD::setCursor(0, 1);
  drawGraphUnit(graphItem);

  LCD::setCursor(9, 1);
  if (isHourGraph) {
    drawHourWord();
  } else {
    drawDayWord();
  }
}

// Экран главного меню: заголовок «НАСТРОЙКИ…» и подпись выбранного пункта.
void drawMenuScreen(const ClockSettingsView& view) {
  const bool isGraphMenuItem =
      view.menuItem >= UI::MenuMode::GraphCO2Hour && view.menuItem <= UI::MenuMode::GraphRainDay;
  const uint8_t graphIndex = static_cast<uint8_t>(view.menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);

  LCD::setCursor(0, 0);
  LCD::printF("HACTPO");
  LCD::write(RUS::J);
  LCD::printF("K");
  LCD::write(RUS::I);
  if (isGraphMenuItem) {
    LCD::printF(" ");
  } else {
    LCD::printF(":");
  }

  LCD::setCursor(0, 1);
  drawMenuItemLabel(view);

  if (isGraphMenuItem) {
    drawGraphMenuItemExtras(view, graphIndex);
  }
}

// Экраны отдельных режимов определяются ниже.

// Экран выбора привязки светодиода.
void drawLedModeScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawLedMode();
  LCD::printF(":");
  LCD::setCursor(0, 1);
  switch (view.ledItem) {
  case LEDController::LEDBindMode::CO2:
    LCD::printF("CO2   ");
    break;
  case LEDController::LEDBindMode::Humidity:
    drawHumidityName();
    LCD::write(RUS::sft);
    break;
  case LEDController::LEDBindMode::Temperature:
    LCD::printF("TEM");
    LCD::write(RUS::P);
    LCD::printF("EPAT");
    LCD::write(RUS::U);
    LCD::printF("PA");
    break;
  case LEDController::LEDBindMode::Rain:
    drawRainName();
    break;
  default:
    break;
  }
}

// Экран настройки яркости LED/экрана.
void drawBrightnessScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  if (isLedItem(view.menuItem)) {
    drawLedBrightness();
  } else {
    drawLcdBrightness();
  }
  LCD::printF(":");
  drawDayNightLabel(view.menuItem);
  LCD::setCursor(0, 1);
  const uint8_t brightnessValue = getBrightnessValue(view.menuItem);
  LCD::printInt(static_cast<long>(brightnessValue));
  LCD::printF("%");
}

// Экран настройки порога ночного режима.
void drawBrightThresholdScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawNightModeLabel(true);
  LCD::setCursor(0, 1);
  LCD::printInt(view.brightThresholdDraft);
}

// Экран коррекции температуры: «+0.9 °C».
void drawTemperatureOffsetScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  LCD::printF("KOPPEK");
  LCD::write(RUS::TS);
  LCD::write(RUS::I);
  LCD::write(RUS::YA);
  LCD::printF(" TEM");
  LCD::write(RUS::P);
  LCD::printF("EPAT.:");
  LCD::setCursor(0, 1);
  const bool isNegative = view.tempOffsetDraft < 0;
  const int magnitude = isNegative ? -view.tempOffsetDraft : view.tempOffsetDraft;
  if (isNegative) {
    LCD::printF("-");
  } else {
    LCD::printF("+");
  }
  LCD::printInt(magnitude / 10);
  LCD::printF(".");
  LCD::printInt(magnitude % 10);
  LCD::printF(" ");
  LCD::write(LCD_DEGREE_CHAR);
  LCD::printF("C");
}

// Экран настройки высоты над уровнем моря.
void drawAltitudeScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawAltitudeLabel(true);
  LCD::setCursor(0, 1);
  LCD::printInt(view.altitudeDraft);
  LCD::printF(" M");
}

}  // namespace ClockSettingsMenu
