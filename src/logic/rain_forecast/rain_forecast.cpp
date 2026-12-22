#include "logic/rain_forecast/rain_forecast.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280/bme280.h"

namespace RainForecast {

static unsigned long s_predictTimer = 0;
static long s_pressureArray[RAIN_FORECAST_PRESSURE_SAMPLE_COUNT];
static int s_rainForecast = 0;

void initRainForecast() {
  s_predictTimer = 0;

  const long initialPressure = static_cast<long>(BME280::getPres() / BME280_PA_TO_MMHG);
  for (long& pressure : s_pressureArray) {
    pressure = initialPressure;
  }
}

void updateRainForecast() {
  if (millis() - s_predictTimer < RAIN_FORECAST_INTERVAL_MS) {
    return;
  }
  s_predictTimer = millis();

  float averagePressure = 0.0F;
  for (byte i = 0; i < RAIN_FORECAST_SAMPLE_COUNT; i++) {
    averagePressure += BME280::getPres();
    delay(RAIN_FORECAST_READ_DELAY_MS);
  }
  averagePressure /= static_cast<float>(RAIN_FORECAST_SAMPLE_COUNT);

  for (byte i = 0; i < RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1; i++) {
    s_pressureArray[i] = s_pressureArray[i + 1];
  }
  s_pressureArray[RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1] = static_cast<long>(averagePressure / BME280_PA_TO_MMHG);

  long sumX = 0;
  long sumY = 0;
  long sumX2 = 0;
  long sumXY = 0;
  for (byte i = 0; i < RAIN_FORECAST_PRESSURE_SAMPLE_COUNT; i++) {
    sumX += i;
    sumY += s_pressureArray[i];
    sumX2 += static_cast<long>(i) * i;
    sumXY += static_cast<long>(i) * s_pressureArray[i];
  }

  const long sampleCount = static_cast<long>(RAIN_FORECAST_PRESSURE_SAMPLE_COUNT);
  const long numerator = (sampleCount * sumXY) - (sumX * sumY);
  const long denominator = (sampleCount * sumX2) - (sumX * sumX);
  const float slope = static_cast<float>(numerator) / static_cast<float>(denominator);
  const int pressureDelta = static_cast<int>(slope * static_cast<float>(RAIN_FORECAST_PRESSURE_SAMPLE_COUNT));
  s_rainForecast =
      static_cast<int>(map(pressureDelta, RAIN_FORECAST_PRESSURE_DELTA_MIN, RAIN_FORECAST_PRESSURE_DELTA_MAX,
                           RAIN_FORECAST_MAP_OUT_MIN, RAIN_FORECAST_MAP_OUT_MAX));
}

int getRainForecast() {
  return s_rainForecast;
}

}  // namespace RainForecast