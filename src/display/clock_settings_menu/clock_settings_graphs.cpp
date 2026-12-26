#include "./clock_settings_graphs.h"

#include "display/rus_chars/rus_chars.h"
#include "drivers/lcd/lcd.h"

namespace ClockSettingsGraphs {

namespace {

/// Возвращает пункт меню графика по его индексу в маске видимости.
UI::MenuMode getGraphItemByIndex(uint8_t graphIndex) {
  return static_cast<UI::MenuMode>(static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour) + graphIndex);
}

/// true, если пункт меню относится к графикам измерений.
bool isGraphMenuMode(UI::MenuMode menuItem) {
  return menuItem >= UI::MenuMode::GraphCO2Hour && menuItem <= UI::MenuMode::GraphRainDay;
}

/// «ЧАС»
void drawHourWord() {
  LCD::write(RUS::CH);
  LCD::printF("AC");
}

/// «ДЕНЬ»
void drawDayWord() {
  LCD::write(RUS::D);
  LCD::printF("EH");
  LCD::write(RUS::sft);
}

}  // namespace

void drawHumidityName() {
  LCD::printF("B");
  LCD::write(RUS::L);
  LCD::printF("A");
  LCD::write(RUS::ZH);
  LCD::printF("H.");
}

void drawRainName() {
  LCD::printF("OCA");
  LCD::write(RUS::D);
  LCD::printF("K");
  LCD::write(RUS::I);
}

namespace {

/// «ГРАФИК: <ДАТЧИК> <ЧАС|ДЕНЬ>» — название датчика и период редактируемого графика.
void drawGraphName(UI::MenuMode graphItem) {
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
bool isHourGraphIndex(uint8_t graphIndex) {
  return graphIndex < static_cast<uint8_t>(UI::MenuMode::GraphRainDay) && (graphIndex & 1U) == 0U;
}

/// Период графика: «ЧАС» или «ДЕНЬ».
void drawGraphPeriodLabel(uint8_t graphIndex) {
  if (isHourGraphIndex(graphIndex)) {
    drawHourWord();
  } else {
    drawDayWord();
  }
}

/// «ВИДИМОСТЬ: ВКЛ|ОТКЛ» для выбранного графика.
void drawVisibilityLabel(uint16_t visibleData, uint8_t graphIndex) {
  const bool isGraphVisibleNow = isGraphVisible(visibleData, graphIndex);
  if (isGraphVisibleNow) {
    LCD::printF("BK");
    LCD::write(RUS::L);
  } else {
    LCD::printF("OTK");
    LCD::write(RUS::L);
  }
}

/// Единица измерения графика: «CO2,ppm», «ВЛ,%», «t,°C», «p,mmPT», «ОСАДКИ,%».
void drawGraphUnit(UI::MenuMode graphItem) {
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

}  // namespace

bool isGraphVisible(uint16_t visibleData, uint8_t graphIndex) {
  return (visibleData & (1U << graphIndex)) != 0U;
}

uint8_t getGraphIndexFromMenuItem(UI::MenuMode menuItem) {
  return static_cast<uint8_t>(menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);
}

bool isGraphMenuItem(UI::MenuMode menuItem) {
  return isGraphMenuMode(menuItem);
}

void drawGraphMenuItemExtras(const ClockSettingsView& view) {
  const uint8_t graphIndex = getGraphIndexFromMenuItem(view.menuItem);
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

}  // namespace ClockSettingsGraphs
