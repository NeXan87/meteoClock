#include "ui/plot_display/plot_display.h"

#include <Arduino.h>

#include "config.h"
#include "display/display/display.h"
#include "drivers/lcd/lcd.h"
#include "logic/plot_data/plot_data.h"
#include "ui/clock_settings/clock_settings.h"

namespace PlotDisplay {

static void drawPlot(int row, int width, int height, int min_val, int max_val, const int* plot_array,
                     const char* label1, const char* label2, int stretch) {
  int max_value = -32000;
  int min_value = 32000;
  for (byte i = 0; i < PLOT_SAMPLES; i++) {
    max_value = max(plot_array[i], max_value);
    min_value = min(plot_array[i], min_value);
  }

  // Меняем пределы графика на фактические значения и отображаем индикатор режима шкалы.
  LCD::setCursor(LCD_PLOT_COLUMN, 0);
  if ((ClockSettings::getMaxOnData() & (1U << (stretch - 1))) > 0U) {
    max_val = max_value;
    min_val = min_value;
    LCD::write(0b01011110);
    LCD::setCursor(LCD_PLOT_COLUMN, 3);
    LCD::write(0);
  } else {
    LCD::write(0);
    LCD::setCursor(LCD_PLOT_COLUMN, 3);
    LCD::write(0b01011110);
  }

  if (min_val >= max_val) {
    max_val = min_val + 1;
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
  LCD::printInt(plot_array[PLOT_SAMPLES - 1]);
  LCD::setCursor(LCD_VALUE_COLUMN, 3);
  LCD::printInt(min_value);

  for (int i = 0; i < width; i++) {
    byte infill = 0;
    byte fract = 0;
    if (plot_array[i] > min_val) {
      infill = static_cast<byte>(static_cast<float>(plot_array[i] - min_val) / (max_val - min_val) * height * 10);
    } else {
      infill = 0;
    }
    fract = static_cast<byte>((float)(infill % 10) * 8 / 10);
    infill = static_cast<byte>(infill / 10);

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

void redrawPlotDisplay(uint8_t mode) {
  Display::loadPlotChars();
  Display::clear();
  switch (mode) {
  case 1:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, CO2_MIN, CO2_MAX, PlotData::getPlotData(PlotData::PlotSeries::CO2_HOUR), "c ",
             "hr", mode);
    break;
  case 2:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, CO2_MIN, CO2_MAX, PlotData::getPlotData(PlotData::PlotSeries::CO2_DAY), "c ",
             "da", mode);
    break;
  case 3:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, HUM_MIN, HUM_MAX, PlotData::getPlotData(PlotData::PlotSeries::HUM_HOUR), "h%",
             "hr", mode);
    break;
  case 4:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, HUM_MIN, HUM_MAX, PlotData::getPlotData(PlotData::PlotSeries::HUM_DAY), "h%",
             "da", mode);
    break;
  case 5:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, TEMP_MIN, TEMP_MAX, PlotData::getPlotData(PlotData::PlotSeries::TEMP_HOUR),
             "t\337", "hr", mode);
    break;
  case 6:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, TEMP_MIN, TEMP_MAX, PlotData::getPlotData(PlotData::PlotSeries::TEMP_DAY),
             "t\337", "da", mode);
    break;
  case 7:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, PRESS_MIN, PRESS_MAX, PlotData::getPlotData(PlotData::PlotSeries::PRESS_HOUR),
             "p ", "hr", mode);
    break;
  case 8:
    drawPlot(3, PLOT_WIDTH, PLOT_HEIGHT, PRESS_MIN, PRESS_MAX, PlotData::getPlotData(PlotData::PlotSeries::PRESS_DAY),
             "p ", "da", mode);
    break;
  default:
    break;
  }
}

}  // namespace PlotDisplay