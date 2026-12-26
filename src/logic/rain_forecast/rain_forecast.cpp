#include "logic/rain_forecast/rain_forecast.h"

#include <stdint.h>

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280/bme280.h"

namespace RainForecast {

static unsigned long s_predictTimer = 0;
static unsigned long s_lastMeasurementCount = 0;
static long s_pressureSum = 0;                                 // сумма выборок давления, Па
static int32_t s_pressureSamples[RAIN_FORECAST_SAMPLE_COUNT];  // выборки давления, Па
static byte s_nextSample = 0;
static byte s_sampleCount = 0;
static int32_t s_pressureArray[RAIN_FORECAST_PRESSURE_SAMPLE_COUNT];  // история давления, Па
static int s_rainForecast = 0;
static bool s_isHistoryInitialized = false;  // true, когда история давления предзаполнена реальным значением

void init() {
  s_predictTimer = 0;
  s_lastMeasurementCount = BME280::getMeasurementCount();
  s_pressureSum = 0;
  s_nextSample = 0;
  s_sampleCount = 0;
  // Если датчик уже успел измерить, история стартует с текущего давления;
  // иначе она будет предзаполнена первым принятым измерением в update().
  s_isHistoryInitialized = s_isHistoryInitialized || s_lastMeasurementCount != 0;
  if (s_isHistoryInitialized) {
    const int32_t initialPressure = BME280::getPres();
    for (int32_t& pressure : s_pressureArray) {
      pressure = initialPressure;
    }
  }
}

void update() {
  if (!BME280::isReady()) {
    return;  // датчик BME280 не отвечает: прогноз не пересчитывается
  }
  const unsigned long now = millis();
  const unsigned long measurementCount = BME280::getMeasurementCount();
  if (measurementCount != s_lastMeasurementCount) {
    s_lastMeasurementCount = measurementCount;
    if (!s_isHistoryInitialized) {
      const int32_t initialPressure = BME280::getPres();
      for (int32_t& pressure : s_pressureArray) {
        pressure = initialPressure;
      }
      s_isHistoryInitialized = true;
    }
    if (s_sampleCount == RAIN_FORECAST_SAMPLE_COUNT) {
      s_pressureSum -= s_pressureSamples[s_nextSample];
    } else {
      ++s_sampleCount;
    }
    s_pressureSamples[s_nextSample] = BME280::getPres();
    s_pressureSum += s_pressureSamples[s_nextSample];
    s_nextSample = static_cast<byte>((s_nextSample + 1) % RAIN_FORECAST_SAMPLE_COUNT);
  }

  if (now - s_predictTimer < RAIN_FORECAST_INTERVAL_MS) {
    return;
  }
  s_predictTimer = now;

  if (s_sampleCount != RAIN_FORECAST_SAMPLE_COUNT) {
    return;
  }

  const long averagePressure = s_pressureSum / s_sampleCount;

  for (byte i = 0; i < RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1; i++) {
    s_pressureArray[i] = s_pressureArray[i + 1];
  }
  s_pressureArray[RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1] = static_cast<int32_t>(averagePressure);

  // Центрированная линейная регрессия наклона давления (Па на интервал): напрямую i * y (~10^5 Па)
  // переполняет long на AVR, поэтому считаем относительно среднего, а шаг i заменён на k = 2i - (n - 1)
  // с тем же нулевым центром — знаменатель получается целым.
  long sumY = 0;
  for (const int32_t& pressure : s_pressureArray) {
    sumY += pressure;
  }
  const long meanPressure = sumY / RAIN_FORECAST_PRESSURE_SAMPLE_COUNT;

  long numerator = 0;
  long denominator = 0;
  for (byte i = 0; i < RAIN_FORECAST_PRESSURE_SAMPLE_COUNT; i++) {
    const long weight = (2 * static_cast<long>(i)) - (RAIN_FORECAST_PRESSURE_SAMPLE_COUNT - 1);
    const long pressureDeviation = s_pressureArray[i] - meanPressure;
    numerator += weight * pressureDeviation;
    denominator += weight * weight;
  }

  // pressureDelta = slope * n; у центрированной формы slope = 2 * numerator / denominator.
  const int pressureDelta = static_cast<int>((2L * numerator * RAIN_FORECAST_PRESSURE_SAMPLE_COUNT) / denominator);
  s_rainForecast =
      static_cast<int>(map(pressureDelta, RAIN_FORECAST_PRESSURE_DELTA_MIN, RAIN_FORECAST_PRESSURE_DELTA_MAX,
                           RAIN_FORECAST_MAP_OUT_MIN, RAIN_FORECAST_MAP_OUT_MAX));
}

int getRainForecast() {
  return s_rainForecast;
}

}  // namespace RainForecast
