#include "./plot_data.h"

#include <Arduino.h>

#include <string.h>

#include "config.h"
#include "drivers/bme280/bme280.h"
#include "drivers/mhz19/mhz19.h"
#include "logic/rain_forecast/rain_forecast.h"

namespace PlotData {

static int16_t s_tempHour[PLOT_SAMPLES];
static int16_t s_tempDay[PLOT_SAMPLES];
static uint8_t s_humHour[PLOT_SAMPLES];
static uint8_t s_humDay[PLOT_SAMPLES];
static int16_t s_pressHour[PLOT_SAMPLES];
static int16_t s_pressDay[PLOT_SAMPLES];
static int16_t s_co2Hour[PLOT_SAMPLES];
static int16_t s_co2Day[PLOT_SAMPLES];
static uint8_t s_rainDay[PLOT_SAMPLES];

static unsigned long s_hourPlotTimer;
static unsigned long s_dayPlotTimer;

static bool isPlotTimerElapsed(unsigned long& timer, unsigned long intervalMs) {
  if (millis() - timer >= intervalMs) {
    timer = millis();
    return true;
  }
  return false;
}

void init() {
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
  memset(s_rainDay, 0, sizeof(s_rainDay));
}

void update() {
  const bool isHourPlotTick = isPlotTimerElapsed(s_hourPlotTimer, PLOT_HOUR_INTERVAL_MS);
  const bool isDayPlotTick = isPlotTimerElapsed(s_dayPlotTimer, PLOT_DAY_INTERVAL_MS);

  if (isHourPlotTick) {
    for (byte i = 0; i < PLOT_SAMPLES - 1; i++) {
      s_tempHour[i] = s_tempHour[i + 1];
      s_humHour[i] = s_humHour[i + 1];
      s_pressHour[i] = s_pressHour[i + 1];
      s_co2Hour[i] = s_co2Hour[i + 1];
    }

    // Датчик BME280 не отвечает: значения не пишутся, в графиках остаются предыдущие.
    if (BME280::isReady()) {
      s_tempHour[PLOT_SAMPLES - 1] = static_cast<int16_t>(BME280::getTemp() / 10);
      s_humHour[PLOT_SAMPLES - 1] = BME280::getHumidity();
      s_pressHour[PLOT_SAMPLES - 1] = BME280::getPresMmHg();
    }
#if (CO2_SENSOR == 1)
    s_co2Hour[PLOT_SAMPLES - 1] = static_cast<int16_t>(MHZ19::getCO2());
#else
    s_co2Hour[PLOT_SAMPLES - 1] = 0;
#endif
  }

  if (isDayPlotTick) {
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
    s_tempDay[PLOT_SAMPLES - 1] = static_cast<int16_t>(averageTemp);
    s_humDay[PLOT_SAMPLES - 1] = static_cast<uint8_t>(averageHumidity);
    s_pressDay[PLOT_SAMPLES - 1] = static_cast<int16_t>(averagePressure);
    s_co2Day[PLOT_SAMPLES - 1] = static_cast<int16_t>(averageCO2);

    // Прогноз осадков не имеет почасового ряда: в суточный график пишется текущее значение.
    for (byte i = 0; i < PLOT_SAMPLES - 1; i++) {
      s_rainDay[i] = s_rainDay[i + 1];
    }
    if (RainForecast::isForecastReady()) {
      const int rainForecast = RainForecast::getRainForecast();
      s_rainDay[PLOT_SAMPLES - 1] = static_cast<uint8_t>(rainForecast);
    }
  }
}

PlotDataView getPlotData(PlotSeries series) {
  switch (series) {
  case PlotSeries::TEMP_HOUR:
    return {s_tempHour, PlotValueType::INT16};
  case PlotSeries::TEMP_DAY:
    return {s_tempDay, PlotValueType::INT16};
  case PlotSeries::HUM_HOUR:
    return {s_humHour, PlotValueType::UINT8};
  case PlotSeries::HUM_DAY:
    return {s_humDay, PlotValueType::UINT8};
  case PlotSeries::PRESS_HOUR:
    return {s_pressHour, PlotValueType::INT16};
  case PlotSeries::PRESS_DAY:
    return {s_pressDay, PlotValueType::INT16};
  case PlotSeries::CO2_HOUR:
    return {s_co2Hour, PlotValueType::INT16};
  case PlotSeries::CO2_DAY:
    return {s_co2Day, PlotValueType::INT16};
  case PlotSeries::RAIN_DAY:
    return {s_rainDay, PlotValueType::UINT8};
  default:
    return {nullptr, PlotValueType::INT16};
  }
}

int16_t getPlotValue(const PlotDataView& plotData, uint8_t index) {
  switch (plotData.valueType) {
  case PlotValueType::INT8:
    return static_cast<const int8_t*>(plotData.data)[index];
  case PlotValueType::UINT8:
    return static_cast<const uint8_t*>(plotData.data)[index];
  case PlotValueType::INT16:
    return static_cast<const int16_t*>(plotData.data)[index];
  default:
    return 0;
  }
}

}  // namespace PlotData
