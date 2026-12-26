#include "./bme280.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

namespace BME280 {

namespace {

struct Calibration {
  uint16_t digT1;
  int16_t digT2;
  int16_t digT3;
  uint16_t digP1;
  int16_t digP2;
  int16_t digP3;
  int16_t digP4;
  int16_t digP5;
  int16_t digP6;
  int16_t digP7;
  int16_t digP8;
  int16_t digP9;
  uint8_t digH1;
  int16_t digH2;
  uint8_t digH3;
  int16_t digH4;
  int16_t digH5;
  int8_t digH6;
};

Calibration s_calibration = {};
int32_t s_tFine = 0;
int16_t s_tempDeci = 0;  // температура, в десятых долях °C
int8_t s_tempOffset = TEMP_OFFSET_DEFAULT;
uint8_t s_hum = 0;   // влажность, %
int32_t s_pres = 0;  // давление, Па
unsigned long s_measurementCount = 0;

// Этапы не-блокирующей инициализации: внутри init()/update() нет delay().
enum class InitStage : uint8_t {
  WaitAfterReset,  // записан программный сброс, ждём завершения копирования калибровки
  Startup,         // конфигурация записана, ждём BME280_STARTUP_DELAY_MS до первого измерения
  Ready,           // инициализация завершена, датчик измеряет
  Failed           // датчик не ответил или конфигурация не удалась
};

InitStage s_initStage = InitStage::Failed;
unsigned long s_nextActionMs = 0;
unsigned long s_lastPollMs = 0;
uint8_t s_readFailureCount = 0;  // подряд неудачных чтений данных во время работы

uint16_t readUint16LE(const uint8_t* data) {
  return static_cast<uint16_t>(data[0]) | (static_cast<uint16_t>(data[1]) << 8);
}

int16_t readInt16LE(const uint8_t* data) {
  return static_cast<int16_t>(readUint16LE(data));
}

int16_t signExtend12(uint16_t value) {
  if ((value & 0x0800U) != 0U) {
    value |= 0xF000U;
  }
  return static_cast<int16_t>(value);
}

bool readRegisters(uint8_t reg, uint8_t* data, uint8_t length) {
  Wire.beginTransmission(BME280_I2C_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(0U) != 0) {
    return false;
  }

  if (Wire.requestFrom(static_cast<uint8_t>(BME280_I2C_ADDRESS), length) != length) {
    while (Wire.available() > 0) {
      Wire.read();
    }
    return false;
  }

  for (uint8_t i = 0; i < length; ++i) {
    if (Wire.available() <= 0) {
      return false;
    }
    data[i] = static_cast<uint8_t>(Wire.read());
  }
  return true;
}

bool readRegister(uint8_t reg, uint8_t& value) {
  return readRegisters(reg, &value, 1);
}

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(BME280_I2C_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readCalibration() {
  uint8_t tempPressureData[26];
  uint8_t humidityData[7];
  const bool isCalibrationRead = readRegisters(BME280_REG_CALIB_T_P, tempPressureData, sizeof(tempPressureData)) &&
                                 readRegisters(BME280_REG_CALIB_H2, humidityData, sizeof(humidityData));
  if (!isCalibrationRead) {
    return false;
  }

  s_calibration.digT1 = readUint16LE(&tempPressureData[0]);
  s_calibration.digT2 = readInt16LE(&tempPressureData[2]);
  s_calibration.digT3 = readInt16LE(&tempPressureData[4]);
  s_calibration.digP1 = readUint16LE(&tempPressureData[6]);
  s_calibration.digP2 = readInt16LE(&tempPressureData[8]);
  s_calibration.digP3 = readInt16LE(&tempPressureData[10]);
  s_calibration.digP4 = readInt16LE(&tempPressureData[12]);
  s_calibration.digP5 = readInt16LE(&tempPressureData[14]);
  s_calibration.digP6 = readInt16LE(&tempPressureData[16]);
  s_calibration.digP7 = readInt16LE(&tempPressureData[18]);
  s_calibration.digP8 = readInt16LE(&tempPressureData[20]);
  s_calibration.digP9 = readInt16LE(&tempPressureData[22]);
  s_calibration.digH1 = tempPressureData[25];
  s_calibration.digH2 = readInt16LE(&humidityData[0]);
  s_calibration.digH3 = humidityData[2];
  s_calibration.digH4 = signExtend12((static_cast<uint16_t>(humidityData[3]) << 4) | (humidityData[4] & 0x0FU));
  s_calibration.digH5 = signExtend12((static_cast<uint16_t>(humidityData[5]) << 4) | (humidityData[4] >> 4));
  s_calibration.digH6 = static_cast<int8_t>(humidityData[6]);
  return true;
}

// Все функции компенсации — целочисленные формулы из datasheet BME280 (BST-BME280-DS002),
// фиксированные коэффициенты (сдвиги, 128, 256, 1024 и т. п.) — часть алгоритма, не параметры.
int32_t compensateTemperature(int32_t adcTemp) {
  int32_t var1 = (((adcTemp >> 3) - (static_cast<int32_t>(s_calibration.digT1) << 1)) *
                  static_cast<int32_t>(s_calibration.digT2)) >>
                 11;
  int32_t var2 = (((((adcTemp >> 4) - static_cast<int32_t>(s_calibration.digT1)) *
                    ((adcTemp >> 4) - static_cast<int32_t>(s_calibration.digT1))) >>
                   12) *
                  static_cast<int32_t>(s_calibration.digT3)) >>
                 14;

  s_tFine = var1 + var2;
  return ((s_tFine * 5) + 128) >> 8;  // температура, в сотых долях °C
}

int32_t compensatePressure(int32_t adcPressure) {
  int64_t var1 = static_cast<int64_t>(s_tFine) - 128000;
  int64_t var2 = var1 * var1 * static_cast<int64_t>(s_calibration.digP6);
  var2 += ((var1 * static_cast<int64_t>(s_calibration.digP5)) << 17);
  var2 += static_cast<int64_t>(s_calibration.digP4) << 35;
  int64_t pressureVar1 = (var1 * var1 * static_cast<int64_t>(s_calibration.digP3)) >> 8;
  int64_t pressureVar2 = (var1 * static_cast<int64_t>(s_calibration.digP2)) << 12;
  var1 = pressureVar1 + pressureVar2;
  var1 = (((static_cast<int64_t>(1) << 47) + var1) * static_cast<int64_t>(s_calibration.digP1)) >> 33;

  if (var1 == 0) {
    return 0;
  }

  int64_t pressure = 1048576 - adcPressure;
  pressure = (((pressure << 31) - var2) * 3125) / var1;
  var1 = (static_cast<int64_t>(s_calibration.digP9) * (pressure >> 13) * (pressure >> 13)) >> 25;
  var2 = (static_cast<int64_t>(s_calibration.digP8) * pressure) >> 19;
  pressure = ((pressure + var1 + var2) >> 8) + (static_cast<int64_t>(s_calibration.digP7) << 4);
  return static_cast<int32_t>((pressure + 128) >> 8);  // давление, Па
}

int32_t compensateHumidity(int32_t adcHumidity) {
  int32_t value = s_tFine - 76800;
  int32_t humidityVar1 = (((adcHumidity << 14) - (static_cast<int32_t>(s_calibration.digH4) << 20) -
                           (static_cast<int32_t>(s_calibration.digH5) * value) + 16384) >>
                          15);
  int32_t humidityVar2 = (((value * static_cast<int32_t>(s_calibration.digH6)) >> 10) *
                          (((value * static_cast<int32_t>(s_calibration.digH3)) >> 11) + 32768));
  humidityVar2 = ((humidityVar2 >> 10) + 2097152);
  humidityVar2 = ((humidityVar2 * static_cast<int32_t>(s_calibration.digH2)) + 8192) >> 14;
  value = humidityVar1 * humidityVar2;
  value -= (((((value >> 15) * (value >> 15)) >> 7) * static_cast<int32_t>(s_calibration.digH1)) >> 4);

  if (value < 0) {
    value = 0;
  } else if (value > 419430400) {
    value = 419430400;
  }
  // Значение в 1/1024 %, округляем до целых процентов.
  return ((value >> 12) + 512) >> 10;
}

}  // namespace

void init() {
  s_initStage = InitStage::Failed;
  s_measurementCount = 0;
  s_readFailureCount = 0;
  Wire.begin();

  uint8_t chipId = 0;
  const bool isChipPresent = readRegister(BME280_REG_CHIP_ID, chipId) && chipId == BME280_CHIP_ID;
  const bool isResetDone = isChipPresent && writeRegister(BME280_REG_RESET, BME280_RESET_COMMAND);
  if (!isResetDone) {
    return;  // датчик не ответил — остаёмся в InitStage::Failed
  }

  s_initStage = InitStage::WaitAfterReset;
  s_nextActionMs = millis() + BME280_RESET_DELAY_MS;
}

// Завершает инициализацию поэтапно, без блокирующих ожиданий.
void advanceInit() {
  if (millis() < s_nextActionMs) {
    return;
  }

  if (s_initStage == InitStage::Startup) {
    s_initStage = InitStage::Ready;
    // Первое измерение считываем сразу, не дожидаясь полного интервала опроса:
    // иначе после загрузки дисплей показывает прочерки в течение BME280_POLL_INTERVAL_MS.
    s_lastPollMs = millis() - BME280_POLL_INTERVAL_MS;
    return;
  }

  uint8_t status = 0;
  const bool isStatusRead = readRegister(BME280_REG_STATUS, status);
  const bool isCalibrating = isStatusRead && (status & BME280_STATUS_CALIBRATING_MASK) != 0U;
  if (isCalibrating) {
    s_nextActionMs = millis() + BME280_CALIBRATION_POLL_DELAY_MS;
    return;
  }

  // Match the previous default sampling: normal mode, x16 oversampling, filter off.
  const bool isConfigWritten = readCalibration() && writeRegister(BME280_REG_CTRL_HUM, BME280_CTRL_HUM_VALUE) &&
                               writeRegister(BME280_REG_CONFIG, BME280_CONFIG_VALUE) &&
                               writeRegister(BME280_REG_CTRL_MEAS, BME280_CTRL_MEAS_VALUE);
  if (!isConfigWritten) {
    s_initStage = InitStage::Failed;
    // Повторная попытка — только после паузы, чтобы не нагружать шину I2C.
    s_nextActionMs = millis() + BME280_REINIT_DELAY_MS;
    return;
  }

  s_initStage = InitStage::Startup;
  s_nextActionMs = millis() + BME280_STARTUP_DELAY_MS;
}

// Считывает данные и обновляет показания. При подряд неудачных чтениях
// переводит датчик в отказ — дисплей покажет прочерки до восстановления связи.
void readMeasurement() {
  uint8_t data[8];
  if (!readRegisters(BME280_REG_DATA, data, sizeof(data))) {
    ++s_readFailureCount;
    if (s_readFailureCount >= BME280_MAX_READ_FAILURES) {
      s_initStage = InitStage::Failed;
      s_nextActionMs = millis() + BME280_REINIT_DELAY_MS;
    }
    return;
  }
  s_readFailureCount = 0;

  int32_t adcPressure = (static_cast<int32_t>(data[0]) << 12) | (static_cast<int32_t>(data[1]) << 4) | (data[2] >> 4);
  int32_t adcTemp = (static_cast<int32_t>(data[3]) << 12) | (static_cast<int32_t>(data[4]) << 4) | (data[5] >> 4);
  int32_t adcHumidity = (static_cast<int32_t>(data[6]) << 8) | static_cast<int32_t>(data[7]);

  const bool isAnyChannelDisabled = adcPressure == BME280_RAW_PRESSURE_DISABLED ||
                                    adcTemp == BME280_RAW_TEMPERATURE_DISABLED ||
                                    adcHumidity == BME280_RAW_HUMIDITY_DISABLED;
  if (isAnyChannelDisabled) {
    return;
  }

  const int32_t temperature = compensateTemperature(adcTemp);
  const int32_t pressure = compensatePressure(adcPressure);
  const int32_t humidity = compensateHumidity(adcHumidity);

  s_tempDeci = static_cast<int16_t>((temperature + 5) / 10);  // из сотых в десятые доли °C
  s_pres = pressure;
  s_hum = static_cast<uint8_t>(humidity);
  ++s_measurementCount;
}

void update() {
  if (s_initStage != InitStage::Ready) {
    advanceInit();
    return;
  }

  const unsigned long now = millis();
  if (now - s_lastPollMs < BME280_POLL_INTERVAL_MS) {
    return;
  }
  s_lastPollMs = now;
  readMeasurement();
}

int16_t getTemp() {
  return static_cast<int16_t>(s_tempDeci + s_tempOffset);
}

bool isReady() {
  return s_initStage == InitStage::Ready && s_measurementCount != 0;
}

void setTempOffset(int8_t offset) {
  const bool isOffsetValid = offset >= TEMP_OFFSET_MIN && offset <= TEMP_OFFSET_MAX && offset % TEMP_OFFSET_STEP == 0;
  if (isOffsetValid) {
    s_tempOffset = offset;
  }
}

int8_t getTempOffset() {
  return s_tempOffset;
}

uint8_t getHumidity() {
  return s_hum;
}

int32_t getPres() {
  return s_pres;
}

int16_t getPresMmHg() {
  const int32_t presMmHg = (s_pres * BME280_MMHG_PER_PA_NUM) / BME280_MMHG_PER_PA_DEN;
  return static_cast<int16_t>(presMmHg);
}

unsigned long getMeasurementCount() {
  return s_measurementCount;
}

}  // namespace BME280
