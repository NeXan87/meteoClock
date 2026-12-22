#include "plot/plot.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/bme280.h"
#include "drivers/mhz19.h"

namespace Plot {

static int tempHourArr[PLOT_SAMPLES], tempDayArr[PLOT_SAMPLES];
static int humHourArr[PLOT_SAMPLES], humDayArr[PLOT_SAMPLES];
static int pressHourArr[PLOT_SAMPLES], pressDayArr[PLOT_SAMPLES];
static int co2HourArr[PLOT_SAMPLES], co2DayArr[PLOT_SAMPLES];

static unsigned long hourPlotTimer;
static unsigned long dayPlotTimer;
static unsigned long hourPlotTimerD;
static unsigned long dayPlotTimerD;

void init() {
  // таймеры для LCD2004
  hourPlotTimer = PLOT_HOUR_INTERVAL_MS;
  dayPlotTimer = PLOT_DAY_INTERVAL_MS;
  hourPlotTimerD = 0;
  dayPlotTimerD = 0;
  // массивы инициализируются нулями
  memset(tempHourArr, 0, sizeof(tempHourArr));
  memset(tempDayArr, 0, sizeof(tempDayArr));
  memset(humHourArr, 0, sizeof(humHourArr));
  memset(humDayArr, 0, sizeof(humDayArr));
  memset(pressHourArr, 0, sizeof(pressHourArr));
  memset(pressDayArr, 0, sizeof(pressDayArr));
  memset(co2HourArr, 0, sizeof(co2HourArr));
  memset(co2DayArr, 0, sizeof(co2DayArr));
}

bool testTimer(unsigned long& dataTimer, unsigned long setTimer) {
  if (millis() - dataTimer >= setTimer) {
    dataTimer = millis();
    return true;
  }
  return false;
}

void tick() {
  if (testTimer(hourPlotTimerD, hourPlotTimer)) {
    for (byte i = 0; i < PLOT_SAMPLES - 1; i++) {
      tempHourArr[i] = tempHourArr[i + 1];
      humHourArr[i] = humHourArr[i + 1];
      pressHourArr[i] = pressHourArr[i + 1];
      co2HourArr[i] = co2HourArr[i + 1];
    }
    tempHourArr[PLOT_SAMPLES - 1] = static_cast<int>(BME280::getTemp());
    humHourArr[PLOT_SAMPLES - 1] = static_cast<int>(BME280::getHumidity());
    pressHourArr[PLOT_SAMPLES - 1] = static_cast<int>(BME280::getPres());
#if (CO2_SENSOR == 1)
    co2HourArr[PLOT_SAMPLES - 1] = MHZ19::getCO2();
#else
    co2HourArr[PLOT_SAMPLES - 1] = 0;
#endif
  }
  if (testTimer(dayPlotTimerD, dayPlotTimer)) {
    long averTemp = 0;
    long averHum = 0;
    long averPress = 0;
    long averCO2 = 0;
    for (byte i = 0; i < PLOT_SAMPLES; i++) {
      averTemp += tempHourArr[i];
      averHum += humHourArr[i];
      averPress += pressHourArr[i];
      averCO2 += co2HourArr[i];
    }
    averTemp /= PLOT_SAMPLES;
    averHum /= PLOT_SAMPLES;
    averPress /= PLOT_SAMPLES;
    averCO2 /= PLOT_SAMPLES;
    for (byte i = 0; i < PLOT_SAMPLES - 1; i++) {
      tempDayArr[i] = tempDayArr[i + 1];
      humDayArr[i] = humDayArr[i + 1];
      pressDayArr[i] = pressDayArr[i + 1];
      co2DayArr[i] = co2DayArr[i + 1];
    }
    tempDayArr[PLOT_SAMPLES - 1] = static_cast<int>(averTemp);
    humDayArr[PLOT_SAMPLES - 1] = static_cast<int>(averHum);
    pressDayArr[PLOT_SAMPLES - 1] = static_cast<int>(averPress);
    co2DayArr[PLOT_SAMPLES - 1] = static_cast<int>(averCO2);
  }
}

int* tempHour() {
  return tempHourArr;
}
int* tempDay() {
  return tempDayArr;
}
int* humHour() {
  return humHourArr;
}
int* humDay() {
  return humDayArr;
}
int* pressHour() {
  return pressHourArr;
}
int* pressDay() {
  return pressDayArr;
}
int* co2Hour() {
  return co2HourArr;
}
int* co2Day() {
  return co2DayArr;
}

}  // namespace Plot
