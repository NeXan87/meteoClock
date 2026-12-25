#include "logic/rain_forecast/rain_forecast.h"

#include <stdint.h>

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280/bme280.h"

namespace RainForecast {

static unsigned long s_predictTimer = 0;
static unsigned long s_lastMeasurementCount = 0;
static float s_pressureSum = 0.0F;
static float s_pressureSamples[RAIN_FORECAST_SAMPLE_COUNT];
static byte s_nextSample = 0;
static byte s_sampleCount = 0;
static int16_t s_pressureArray[RAIN_FORECAST_PRESSURE_SAMPLE_COUNT];
static int s_rainForecast = 0;

void initRainForecast() {
  s_predictTimer = 0;
  s_lastMeasurementCount = BME280::getMeasurementCount();
  s_pressureSum = 0.0F;
  s_nextSample = 0;
  s_sampleCount = 0;

  const int16_t initialPressure = static_cast<int16_t>(BME280::getPres() / BME280_PA_TO_MMHG);
  for (int16_t& pressure : s_pressureArray) {
    pressure = initialPressure;
  }
}

void updateRainForecast() {
  const unsigned long now = millis();
  const unsigned long measurementCount = BME280::getMeasurementCount();
  if (measurementCount != s_lastMeasurementCount) {
    s_lastMeasurementCount = measurementCount;
    if (s_sampleCount == RAIN_FORECAST_SAMPLE_COUNT) {
      s_pressureSum -= s_pressureSamples[s_nextSample];
    } else {
      ++s_sampleCount;
    }
    s_pressureSamples[s_nextSample] = BME280::getPres();
    s_pressureSum += s_pressureSamples[s_nextSample];
    s_nextSample = (s_nextSample + 1) % RAIN_FORECAST_SAMPLE_COUNT;
  }

  if (now - s_predictTimer < RAIN_FORECAST_INTERVAL_MS) {
    return;
  }
  s_predictTimer = now;

  if (s_sampleCount != RAIN_FORECAST_SAMPLE_COUNT) {
    return;
  }

  const float averagePressure = s_pressureSum / static_cast<float>(s_sampleCount);

  for (byte i = 0; i < RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1; i++) {
    s_pressureArray[i] = s_pressureArray[i + 1];
  }
  s_pressureArray[RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1] =
      static_cast<int16_t>(averagePressure / BME280_PA_TO_MMHG);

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