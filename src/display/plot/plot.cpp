#include "./plot.h"

#include <Arduino.h>

#include "config.h"
#include "display/custom_chars/custom_chars.h"
#include "drivers/lcd/lcd.h"
#include "logic/plot_data/plot_data.h"

namespace PlotDisplay {

namespace {

/// Ищет фактические минимум и максимум по всем точкам набора графика.
void findDataRange(const PlotData::PlotDataView& plotData, int& min_value, int& max_value) {
  min_value = 32000;
  max_value = -32000;
  for (byte i = 0; i < PLOT_SAMPLES; i++) {
    const int16_t plotValue = PlotData::getPlotValue(plotData, i);
    max_value = max(plotValue, max_value);
    min_value = min(plotValue, min_value);
  }
}

/// Рисует индикатор режима шкалы (стрелка «→» у максимума или минимума) и вертикальную ось.
void drawScaleIndicators(bool isAutoScale) {
  LCD::setCursor(LCD_PLOT_COLUMN, 0);
  if (isAutoScale) {
    LCD::write(LCD_CHAR_ARROW_RIGHT);
    LCD::setCursor(LCD_PLOT_COLUMN, 3);
    LCD::write(LCD_CHAR_PLOT_MARKER);
  } else {
    LCD::write(LCD_CHAR_PLOT_MARKER);
    LCD::setCursor(LCD_PLOT_COLUMN, 3);
    LCD::write(LCD_CHAR_ARROW_RIGHT);
  }
  LCD::setCursor(LCD_PLOT_COLUMN, 1);
  LCD::write(LCD_CHAR_PLOT_AXIS);
  LCD::setCursor(LCD_PLOT_COLUMN, 2);
  LCD::write(LCD_CHAR_PLOT_AXIS);
}

/// Выводит текстовый блок значений справа: максимум, метку режима, текущее значение, минимум.
void drawValues(const PlotData::PlotDataView& plotData, const char* label1, const char* label2, int min_value,
                       int max_value) {
  const int16_t lastValue = PlotData::getPlotValue(plotData, PLOT_SAMPLES - 1);
  LCD::setCursor(LCD_VALUE_COLUMN, 0);
  LCD::printInt(max_value);
  LCD::setCursor(LCD_VALUE_COLUMN, 1);
  LCD::print(label1);
  LCD::print(label2);
  LCD::setCursor(LCD_VALUE_COLUMN, 2);
  LCD::printInt(lastValue);
  LCD::setCursor(LCD_VALUE_COLUMN, 3);
  LCD::printInt(min_value);
}

/// Считает заливку одного столбика: целые ячейки и дробную ступень в слоте 0–7.
void computeColumnFill(int16_t plotValue, int32_t scaleMin, int32_t scaleMax, byte& infill, byte& fract) {
  infill = 0;
  fract = 0;
  if (plotValue <= scaleMin) {
    return;
  }
  const uint32_t valueOffset = static_cast<uint32_t>(static_cast<int32_t>(plotValue) - scaleMin);
  const uint32_t scaleRange = static_cast<uint32_t>(scaleMax - scaleMin);
  const uint32_t scaledInfill = valueOffset * static_cast<uint32_t>(PLOT_HEIGHT) * PLOT_BAR_FRACT_FACTOR / scaleRange;
  const uint32_t maxScaledInfill = static_cast<uint32_t>(PLOT_HEIGHT) * PLOT_BAR_FRACT_FACTOR;
  const uint32_t boundedInfill = min(scaledInfill, maxScaledInfill);
  fract = static_cast<byte>((boundedInfill % PLOT_BAR_FRACT_FACTOR) * PLOT_CELL_ROWS / PLOT_BAR_FRACT_FACTOR);
  infill = static_cast<byte>(boundedInfill / PLOT_BAR_FRACT_FACTOR);
}

/// Рисует столбики графика в фиксированном поле: целые ячейки заливки и дробная верхняя ступень.
void drawPlotBars(const PlotData::PlotDataView& plotData, int32_t scaleMin, int32_t scaleMax) {
  const uint8_t row = PLOT_BAR_ROW;
  for (uint8_t i = 0; i < PLOT_WIDTH; i++) {
    byte infill = 0;
    byte fract = 0;
    const int16_t plotValue = PlotData::getPlotValue(plotData, i);
    computeColumnFill(plotValue, scaleMin, scaleMax, infill, fract);

    for (uint8_t n = 0; n < PLOT_HEIGHT; n++) {
      if (n < infill && infill > 0) {
        LCD::setCursor(i, static_cast<uint8_t>(row - n));
        LCD::write(LCD_CHAR_PLOT_FULL);
      }
      if (n >= infill) {
        LCD::setCursor(i, static_cast<uint8_t>(row - n));
        if (n == 0 && fract == 0) {
          fract++;
        }
        if (fract > 0) {
          LCD::write(fract);
        } else {
          LCD::write(LCD_CHAR_PLOT_EMPTY);
        }
        for (uint8_t k = n + 1; k < PLOT_HEIGHT; k++) {
          LCD::setCursor(i, static_cast<uint8_t>(row - k));
          LCD::write(LCD_CHAR_PLOT_EMPTY);
        }
        break;
      }
    }
  }
}

/// Отображает шапку графика: индикация режима шкалы, текстовые значения и пределы шкалы для столбиков.
void drawPlotInfo(int min_val, int max_val, const PlotData::PlotDataView& plotData, const char* label1,
                  const char* label2, uint8_t scaleIndex, uint16_t maxOnData, int32_t& scaleMin, int32_t& scaleMax) {
  int max_value = 0;
  int min_value = 0;
  findDataRange(plotData, min_value, max_value);

  scaleMin = min_val;
  scaleMax = max_val;

  // Меняем пределы графика на фактические значения и отображаем метку режима шкалы.
  const bool isAutoScale = (maxOnData & (1U << scaleIndex)) > 0U;
  if (isAutoScale) {
    scaleMax = max_value;
    scaleMin = min_value;
  }
  drawScaleIndicators(isAutoScale);

  if (scaleMin >= scaleMax) {
    scaleMax = scaleMin + 1;
  }

  drawValues(plotData, label1, label2, min_value, max_value);
}

/// Отображает график: шапка со шкалой и значениями, затем столбики.
void drawPlot(int min_val, int max_val, const PlotData::PlotDataView& plotData, const char* label1,
              const char* label2, uint8_t scaleIndex, uint16_t maxOnData) {
  int32_t scaleMin = 0;
  int32_t scaleMax = 0;
  drawPlotInfo(min_val, max_val, plotData, label1, label2, scaleIndex, maxOnData, scaleMin, scaleMax);
  drawPlotBars(plotData, scaleMin, scaleMax);
}

}  // namespace

void redrawPlotDisplay(UI::Mode mode, uint16_t maxOnData) {
  CustomChars::loadPlotChars();
  LCD::clear();
  const uint8_t scaleIndex = static_cast<uint8_t>(mode) - static_cast<uint8_t>(UI::Mode::GraphCO2Hour);
  PlotData::PlotDataView plotData = {nullptr, PlotData::PlotValueType::INT16};
  switch (mode) {
  case UI::Mode::GraphCO2Hour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::CO2_HOUR);
    drawPlot(CO2_MIN, CO2_MAX, plotData, "c ", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphCO2Day:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::CO2_DAY);
    drawPlot(CO2_MIN, CO2_MAX, plotData, "c ", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphHumHour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::HUM_HOUR);
    drawPlot(HUM_MIN, HUM_MAX, plotData, "h%", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphHumDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::HUM_DAY);
    drawPlot(HUM_MIN, HUM_MAX, plotData, "h%", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphTempHour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::TEMP_HOUR);
    drawPlot(TEMP_MIN, TEMP_MAX, plotData, "t\337", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphTempDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::TEMP_DAY);
    drawPlot(TEMP_MIN, TEMP_MAX, plotData, "t\337", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphPressHour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::PRESS_HOUR);
    drawPlot(PRESS_MIN, PRESS_MAX, plotData, "p ", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphPressDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::PRESS_DAY);
    drawPlot(PRESS_MIN, PRESS_MAX, plotData, "p ", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphRainDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::RAIN_DAY);
    drawPlot(RAIN_MIN, RAIN_MAX, plotData, "r%", "da", scaleIndex, maxOnData);
    break;
  default:
    break;
  }
}

}  // namespace PlotDisplay
