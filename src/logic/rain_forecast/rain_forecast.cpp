#include "logic/rain_forecast/rain_forecast.h"

#include <stdint.h>

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280/bme280.h"
#include "drivers/rtc/rtc.h"

// Буквы Замбретти лежат во flash (PROGMEM): на AVR чтение только через
// pgm_read_byte(); в нативных сборках таблица обычная — читается разыменованием.
#ifdef ARDUINO_ARCH_AVR
#include <avr/pgmspace.h>
#define ZAM_TABLE_PROGMEM       PROGMEM
#define ZAM_TABLE_READ(pointer) pgm_read_byte(pointer)
#else
#define ZAM_TABLE_PROGMEM
#define ZAM_TABLE_READ(pointer) (*(pointer))
#endif

static_assert(RAIN_FORECAST_HISTORY_COUNT == 6, "Least-squares coefficients require six history points");

namespace RainForecast {

// Буквы Замбретти (способ №2, гайд monatkodenis): индекс = целая часть Z.
// Рост:      A B B C F G I J L M M Q T Y          (14 букв)
// Падение:   B D H O R U V X X Z                  (10 букв)
// Стационар: A B B B E K N N P P S W W W X X X Z  (18 букв)
static const char ZAM_LETTERS_RISE[] ZAM_TABLE_PROGMEM = "ABBCFGIJLMMQTY";
static const char ZAM_LETTERS_FALL[] ZAM_TABLE_PROGMEM = "BDHORUVXXZ";
static const char ZAM_LETTERS_STEADY[] ZAM_TABLE_PROGMEM = "ABBBEKNNPPSWWXXXZ";

static_assert(sizeof(ZAM_LETTERS_RISE) - 1 <= RAIN_FORECAST_ZAM_INDEX_MAX, "Rise table exceeds Zambretti alphabet");
static_assert(sizeof(ZAM_LETTERS_FALL) - 1 <= RAIN_FORECAST_ZAM_INDEX_MAX, "Fall table exceeds Zambretti alphabet");
static_assert(sizeof(ZAM_LETTERS_STEADY) - 1 <= RAIN_FORECAST_ZAM_INDEX_MAX, "Steady table exceeds Zambretti alphabet");

static unsigned long s_predictTimer = 0;
static unsigned long s_lastMeasurementCount = 0;
static long s_pressureSum = 0;                                 // сумма выборок давления, Па
static int32_t s_pressureSamples[RAIN_FORECAST_SAMPLE_COUNT];  // выборки давления, Па
static byte s_nextSample = 0;
static byte s_sampleCount = 0;
static uint32_t s_pressureHistory[RAIN_FORECAST_HISTORY_COUNT];  // точки тренда, Па над ур. моря
static uint8_t s_historyCount = 0;
static int s_rainForecast = 0;
static bool s_isForecastReady = false;
static int s_altitude = ALTITUDE_DEFAULT;  // высота над уровнем моря, м

// Приведение давления к уровню моря целочисленно:
// P0 = P + P * ALTITUDE_M / 8432 ≡ P + P / (8432 / ALTITUDE_M).
static uint32_t toSeaLevelPa(uint32_t pressurePa) {
  if (s_altitude == 0) {
    return pressurePa;
  }
  const uint32_t divisor = RAIN_FORECAST_SEA_LEVEL_FACTOR / static_cast<uint32_t>(s_altitude);
  return pressurePa + (pressurePa / divisor);
}

// Взвешенное изменение давления по 6 равноотстоящим точкам (единицы — Па на окно/35).
// Пары симметричны: (5−0), (4−1), (3−2) с весами EDGE, INNER, CENTER соответственно.
static int32_t weightedChange() {
  const int8_t pairWeights[RAIN_FORECAST_LS_PAIR_COUNT] = {RAIN_FORECAST_LS_EDGE_WEIGHT,
                                                           RAIN_FORECAST_LS_INNER_WEIGHT,
                                                           RAIN_FORECAST_LS_CENTER_WEIGHT};
  const uint8_t lastIndex = RAIN_FORECAST_HISTORY_COUNT - 1U;
  int32_t change = 0;
  for (uint8_t pair = 0; pair < RAIN_FORECAST_LS_PAIR_COUNT; ++pair) {
    change += static_cast<int32_t>(pairWeights[pair]) *
              (static_cast<int32_t>(s_pressureHistory[lastIndex - pair]) -
               static_cast<int32_t>(s_pressureHistory[pair]));
  }
  return change;
}

// Тренд давления: -1 падение, 0 стационар, 1 рост (с мёртвой зоной).
static int8_t calculateTrend() {
  const int32_t change = weightedChange();
  const int32_t deadband = static_cast<int32_t>(RAIN_FORECAST_ZAM_LS_DEADBAND);
  if (change <= -deadband) {
    return -1;
  }
  if (change >= deadband) {
    return 1;
  }
  return 0;
}

// Способ №2 (гайд monatkodenis): Z = k*(P0 − p100/100) + 0,5, целая часть Z — индекс буквы.
// Сезонная поправка по оригинальному правилу Замбретти: летний рост смягчается
// (+3,2 гПа к давлению), зимнее падение усиливается (−3,2 гПа); вне сезона — без поправки.
// Арифметика целочисленная: давление в сотых долях гПа (p100), коэффициенты умножены на 10^6.
// Поправка по ветру (±0,9…±11,5 гПа) не применяется — анемометра в схеме нет.
// При выходе за диапазон индекс зажимается на крайних буквах.
static int calcZambrettiPercent(uint16_t pressureHpa, int8_t trend, uint8_t month) {
  const bool isSummer = month >= RAIN_FORECAST_ZAM_SUMMER_START_MONTH && month <= RAIN_FORECAST_ZAM_SUMMER_END_MONTH;
  const bool isSeasonKnown = month != 0;

  int32_t p100 = static_cast<int32_t>(pressureHpa) * 100;
  if (isSeasonKnown) {
    if (trend > 0 && isSummer) {
      p100 += RAIN_FORECAST_ZAM_SEASON_SHIFT_P100;  // летний рост: мягче прогноз
    } else if (trend < 0 && !isSummer) {
      p100 -= RAIN_FORECAST_ZAM_SEASON_SHIFT_P100;  // зимнее падение: жёстче прогноз
    }
  }

  const char* letters = nullptr;
  int32_t count = 0;
  int32_t idx = 0;
  if (trend > 0) {
    idx = ((RAIN_FORECAST_ZAM_RISE_NUM * (RAIN_FORECAST_ZAM_RISE_P_REF - p100)) +
           RAIN_FORECAST_ZAM_ROUND_OFFSET) /
          RAIN_FORECAST_ZAM_SCALE;
    letters = ZAM_LETTERS_RISE;
    count = static_cast<int32_t>(sizeof(ZAM_LETTERS_RISE)) - 1;
  } else if (trend < 0) {
    idx = ((RAIN_FORECAST_ZAM_FALL_NUM * (RAIN_FORECAST_ZAM_FALL_P_REF - p100)) +
           RAIN_FORECAST_ZAM_ROUND_OFFSET) /
          RAIN_FORECAST_ZAM_SCALE;
    letters = ZAM_LETTERS_FALL;
    count = static_cast<int32_t>(sizeof(ZAM_LETTERS_FALL)) - 1;
  } else {
    idx = ((RAIN_FORECAST_ZAM_STEADY_NUM * (RAIN_FORECAST_ZAM_STEADY_P_REF - p100)) +
           RAIN_FORECAST_ZAM_ROUND_OFFSET) /
          RAIN_FORECAST_ZAM_SCALE;
    letters = ZAM_LETTERS_STEADY;
    count = static_cast<int32_t>(sizeof(ZAM_LETTERS_STEADY)) - 1;
  }
  if (idx < 0) {
    idx = 0;
  } else if (idx >= count) {
    idx = count - 1;
  }
  // Буква 'A'..'Z' → индекс в алфавите с нуля (0..25) → процент шкалы: индекс * шаг.
  const int letterIndex = static_cast<int>(ZAM_TABLE_READ(&letters[idx])) - static_cast<int>('A');
  int percent = letterIndex * RAIN_FORECAST_ZAM_PERCENT_STEP;
  if (percent > RAIN_FORECAST_PERCENT_MAX) {
    percent = RAIN_FORECAST_PERCENT_MAX;
  }
  if (percent < RAIN_FORECAST_PERCENT_MIN) {
    percent = RAIN_FORECAST_PERCENT_MIN;
  }
  return percent;
}

void init() {
  s_predictTimer = 0;
  s_lastMeasurementCount = BME280::getMeasurementCount();
  s_pressureSum = 0;
  s_nextSample = 0;
  s_sampleCount = 0;
  s_historyCount = 0;
  s_isForecastReady = false;
}

void setAltitude(int meters) {
  if (meters < ALTITUDE_MIN) {
    meters = ALTITUDE_MIN;
  }
  if (meters > ALTITUDE_MAX) {
    meters = ALTITUDE_MAX;
  }
  s_altitude = meters;
}

int getAltitude() {
  return s_altitude;
}

void update() {
  if (!BME280::isReady()) {
    return;  // датчик BME280 не отвечает: прогноз не пересчитывается
  }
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
  const uint32_t seaLevelPressure = toSeaLevelPa(static_cast<uint32_t>(averagePressure));
  if (s_historyCount < RAIN_FORECAST_HISTORY_COUNT) {
    s_pressureHistory[s_historyCount] = seaLevelPressure;
    ++s_historyCount;
  } else {
    for (uint8_t i = 0; i < (RAIN_FORECAST_HISTORY_COUNT - 1U); ++i) {
      s_pressureHistory[i] = s_pressureHistory[i + 1];
    }
    s_pressureHistory[RAIN_FORECAST_HISTORY_COUNT - 1] = seaLevelPressure;
  }

  if (s_historyCount != RAIN_FORECAST_HISTORY_COUNT) {
    return;  // окно тренда ещё не набрано
  }

  // Месяц для сезонной поправки Замбретти: из RTC, 0 — если RTC недоступна (поправка отключена).
  const uint8_t month = RTC::isReady() ? RTC::getDate().month : static_cast<uint8_t>(0);
  const uint16_t pressureHpa = static_cast<uint16_t>(seaLevelPressure / 100U);
  s_rainForecast = calcZambrettiPercent(pressureHpa, calculateTrend(), month);
  s_isForecastReady = true;
}

int getRainForecast() {
  return s_rainForecast;
}

bool isForecastReady() {
  return s_isForecastReady;
}

}  // namespace RainForecast
