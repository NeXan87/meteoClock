#include "logic/plot_data/plot_data.h"

#include <Arduino.h>

#include <string.h>

#include "config.h"
#include "drivers/bme280/bme280.h"
#include "drivers/mhz19/mhz19.h"

namespace PlotData {

static int s_tempHour[PLOT_SAMPLES];
static int s_tempDay[PLOT_SAMPLES];
static int s_humHour[PLOT_SAMPLES];
static int s_humDay[PLOT_SAMPLES];
static int s_pressHour[PLOT_SAMPLES];
static int s_pressDay[PLOT_SAMPLES];
static int s_co2Hour[PLOT_SAMPLES];
static int s_co2Day[PLOT_SAMPLES];

static unsigned long s_hourPlotTimer;
static unsigned long s_dayPlotTimer;

static bool isPlotTimerElapsed(unsigned long& timer, unsigned long intervalMs) {
  if (millis() - timer >= intervalMs) {
    timer = millis();
    return true;
  }
  return false;
}

void initPlotData() {
  s_hourPlotTimer = 0;
  s_dayPlotTimer = 0;

  memset(s_tempHour, 0, sizeof(s_tempHour));
  memset(s_tempDay, 0, sizeof(s_tempDay));
  memset(s_humHour, 0, sizeof(s_humHour));
  memset(s_humDay, 0, sizeof(s_humDay));
  memset(s_pressHour, 0, sizeof(s_pressHour));
  memset(s_pressDay, 0, sizeof(s_pressDay));
  memset(s_co2Hour, 0, sizeof(s_co2Hour));
  memset(s_co2Day, 0, sizeof(s_co2Day));
}

void updatePlotData() {
  if (isPlotTimerElapsed(s_hourPlotTimer, PLOT_HOUR_INTERVAL_MS)) {
    for (byte i = 0; i < PLOT_SAMPLES - 1; i++) {
      s_tempHour[i] = s_tempHour[i + 1];
      s_humHour[i] = s_humHour[i + 1];
      s_pressHour[i] = s_pressHour[i + 1];
      s_co2Hour[i] = s_co2Hour[i + 1];
    }

    s_tempHour[PLOT_SAMPLES - 1] = static_cast<int>(BME280::getTemp());
    s_humHour[PLOT_SAMPLES - 1] = static_cast<int>(BME280::getHumidity());
    s_pressHour[PLOT_SAMPLES - 1] = static_cast<int>(BME280::getPres());
#if (CO2_SENSOR == 1)
    s_co2Hour[PLOT_SAMPLES - 1] = MHZ19::getCO2();
#else
    s_co2Hour[PLOT_SAMPLES - 1] = 0;
#endif
  }

  if (isPlotTimerElapsed(s_dayPlotTimer, PLOT_DAY_INTERVAL_MS)) {
    long averageTemp = 0;
    long averageHumidity = 0;
    long averagePressure = 0;
    long averageCO2 = 0;
    for (byte i = 0; i < PLOT_SAMPLES; i++) {
      averageTemp += s_tempHour[i];
      averageHumidity += s_humHour[i];
      averagePressure += s_pressHour[i];
      averageCO2 += s_co2Hour[i];
    }
    averageTemp /= PLOT_SAMPLES;
    averageHumidity /= PLOT_SAMPLES;
    averagePressure /= PLOT_SAMPLES;
    averageCO2 /= PLOT_SAMPLES;

    for (byte i = 0; i < PLOT_SAMPLES - 1; i++) {
      s_tempDay[i] = s_tempDay[i + 1];
      s_humDay[i] = s_humDay[i + 1];
      s_pressDay[i] = s_pressDay[i + 1];
      s_co2Day[i] = s_co2Day[i + 1];
    }
    s_tempDay[PLOT_SAMPLES - 1] = static_cast<int>(averageTemp);
    s_humDay[PLOT_SAMPLES - 1] = static_cast<int>(averageHumidity);
    s_pressDay[PLOT_SAMPLES - 1] = static_cast<int>(averagePressure);
    s_co2Day[PLOT_SAMPLES - 1] = static_cast<int>(averageCO2);
  }
}

const int* getPlotData(PlotSeries series) {
  switch (series) {
  case PlotSeries::TEMP_HOUR:
    return s_tempHour;
  case PlotSeries::TEMP_DAY:
    return s_tempDay;
  case PlotSeries::HUM_HOUR:
    return s_humHour;
  case PlotSeries::HUM_DAY:
    return s_humDay;
  case PlotSeries::PRESS_HOUR:
    return s_pressHour;
  case PlotSeries::PRESS_DAY:
    return s_pressDay;
  case PlotSeries::CO2_HOUR:
    return s_co2Hour;
  case PlotSeries::CO2_DAY:
    return s_co2Day;
  default:
    return nullptr;
  }
}

}  // namespace PlotData