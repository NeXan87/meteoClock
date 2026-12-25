#include "./plot.h"

#include <Arduino.h>

#include "config.h"
#include "display/custom_chars/custom_chars.h"
#include "drivers/lcd/lcd.h"
#include "logic/plot_data/plot_data.h"

namespace PlotDisplay {

static void drawPlot(int row, int width, int height, int min_val, int max_val, const PlotData::PlotDataView& plotData,
                     const char* label1, const char* label2, uint8_t scaleIndex, uint16_t maxOnData) {
  int max_value = -32000;
  int min_value = 32000;
  for (byte i = 0; i < PLOT_SAMPLES; i++) {
    const int16_t plotValue = PlotData::getPlotValue(plotData, i);
    max_value = max(plotValue, max_value);
    min_value = min(plotValue, min_value);
  }

  int32_t scaleMin = min_val;
  int32_t scaleMax = max_val;

  // Меняем пределы графика на фактические значения и отображаем метку режима шкалы.
  LCD::setCursor(LCD_PLOT_COLUMN, 0);
  if ((maxOnData & (1U << scaleIndex)) > 0U) {
    scaleMax = max_value;
    scaleMin = min_value;
    LCD::write(0b01011110);
    LCD::setCursor(LCD_PLOT_COLUMN, 3);
    LCD::write(0);
  } else {
    LCD::write(0);
    LCD::setCursor(LCD_PLOT_COLUMN, 3);
    LCD::write(0b01011110);
  }

  if (scaleMin >= scaleMax) {
    scaleMax = scaleMin + 1;
  }
  LCD::setCursor(LCD_PLOT_COLUMN, 1);
  LCD::write(209);
  LCD::setCursor(LCD_PLOT_COLUMN, 2);
  LCD::write(209);

  LCD::setCursor(LCD_VALUE_COLUMN, 0);
  LCD::printInt(max_value);
  LCD::setCursor(LCD_VALUE_COLUMN, 1);
  LCD::print(label1);
  LCD::print(label2);
  LCD::setCursor(LCD_VALUE_COLUMN, 2);
  LCD::printInt(PlotData::getPlotValue(plotData, PLOT_SAMPLES - 1));
  LCD::setCursor(LCD_VALUE_COLUMN, 3);
  LCD::printInt(min_value);

  for (int i = 0; i < width; i++) {
    byte infill = 0;
    byte fract = 0;
    const int16_t plotValue = PlotData::getPlotValue(plotData, i);
    if (plotValue > scaleMin) {
      const uint32_t valueOffset = static_cast<uint32_t>(static_cast<int32_t>(plotValue) - scaleMin);
      const uint32_t scaleRange = static_cast<uint32_t>(scaleMax - scaleMin);
      const uint32_t scaledInfill = valueOffset * static_cast<uint32_t>(height) * 10U / scaleRange;
      const uint32_t maxScaledInfill = static_cast<uint32_t>(height) * 10U;
      const uint32_t boundedInfill = min(scaledInfill, maxScaledInfill);
      fract = static_cast<byte>((boundedInfill % 10U) * 8U / 10U);
      infill = static_cast<byte>(boundedInfill / 10U);
    } else {
      infill = 0;
    }

    for (int n = 0; n < height; n++) {
      if (n < infill && infill > 0) {
        LCD::setCursor(static_cast<uint8_t>(i), static_cast<uint8_t>(row - n));
        LCD::write(static_cast<uint8_t>(255));
      }
      if (n >= infill) {
        LCD::setCursor(static_cast<uint8_t>(i), static_cast<uint8_t>(row - n));
        if (n == 0 && fract == 0) {
          fract++;
        }
        if (fract > 0) {
          LCD::write(static_cast<uint8_t>(fract));
        } else {
          LCD::write(static_cast<uint8_t>(16));
        }
        for (int k = n + 1; k < height; k++) {
          LCD::setCursor(static_cast<uint8_t>(i), static_cast<uint8_t>(row - k));
          LCD::write(static_cast<uint8_t>(16));
        }
        break;
      }
    }
  }
}

void redrawPlotDisplay(UI::Mode mode, uint16_t maxOnData) {
  CustomChars::loadPlotChars();
  LCD::clear();
  const uint8_t scaleIndex = static_cast<uint8_t>(mode) - static_cast<uint8_t>(UI::Mode::GraphCO2Hour);
  PlotData::PlotDataView plotData = {nullptr, PlotData::PlotValueType::INT16};
  switch (mode) {
  case UI::Mode::GraphCO2Hour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::CO2_HOUR);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, CO2_MIN, CO2_MAX, plotData, "c ", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphCO2Day:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::CO2_DAY);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, CO2_MIN, CO2_MAX, plotData, "c ", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphHumHour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::HUM_HOUR);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, HUM_MIN, HUM_MAX, plotData, "h%", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphHumDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::HUM_DAY);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, HUM_MIN, HUM_MAX, plotData, "h%", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphTempHour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::TEMP_HOUR);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, TEMP_MIN, TEMP_MAX, plotData, "t\337", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphTempDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::TEMP_DAY);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, TEMP_MIN, TEMP_MAX, plotData, "t\337", "da", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphPressHour:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::PRESS_HOUR);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, PRESS_MIN, PRESS_MAX, plotData, "p ", "hr", scaleIndex, maxOnData);
    break;
  case UI::Mode::GraphPressDay:
    plotData = PlotData::getPlotData(PlotData::PlotSeries::PRESS_DAY);
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, PRESS_MIN, PRESS_MAX, plotData, "p ", "da", scaleIndex, maxOnData);
    break;
  default:
    break;
  }
}

}  // namespace PlotDisplay
