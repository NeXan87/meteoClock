#include "drivers/bme280.h"

#include <Arduino.h>
#include <Wire.h>

namespace BME280 {

namespace {

constexpr uint8_t BME280_I2C_ADDRESS = 0x76;
constexpr uint8_t BME280_CHIP_ID = 0x60;

constexpr uint8_t REG_CALIB_T_P = 0x88;
constexpr uint8_t REG_CHIP_ID = 0xD0;
constexpr uint8_t REG_RESET = 0xE0;
constexpr uint8_t REG_CALIB_H2 = 0xE1;
constexpr uint8_t REG_CTRL_HUM = 0xF2;
constexpr uint8_t REG_STATUS = 0xF3;
constexpr uint8_t REG_CTRL_MEAS = 0xF4;
constexpr uint8_t REG_CONFIG = 0xF5;
constexpr uint8_t REG_DATA = 0xF7;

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
float s_temp = 0.0F;
float s_hum = 0.0F;
float s_pres = 0.0F;
int s_rain = 0;
bool s_initialized = false;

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
  if (Wire.endTransmission(0) != 0) {
    return false;
  }

  if (Wire.requestFrom(BME280_I2C_ADDRESS, length) != length) {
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
  if (!readRegisters(REG_CALIB_T_P, tempPressureData, sizeof(tempPressureData)) ||
      !readRegisters(REG_CALIB_H2, humidityData, sizeof(humidityData))) {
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

float compensateTemperature(int32_t adcTemp) {
  int32_t var1 = (((adcTemp >> 3) - (static_cast<int32_t>(s_calibration.digT1) << 1)) *
                  static_cast<int32_t>(s_calibration.digT2)) >>
                 11;
  int32_t var2 = (((((adcTemp >> 4) - static_cast<int32_t>(s_calibration.digT1)) *
                    ((adcTemp >> 4) - static_cast<int32_t>(s_calibration.digT1))) >>
                   12) *
                  static_cast<int32_t>(s_calibration.digT3)) >>
                 14;

  s_tFine = var1 + var2;
  int32_t temperature = ((s_tFine * 5) + 128) >> 8;
  return static_cast<float>(temperature) / 100.0F;
}

float compensatePressure(int32_t adcPressure) {
  int64_t var1 = static_cast<int64_t>(s_tFine) - 128000;
  int64_t var2 = var1 * var1 * static_cast<int64_t>(s_calibration.digP6);
  var2 += ((var1 * static_cast<int64_t>(s_calibration.digP5)) << 17);
  var2 += static_cast<int64_t>(s_calibration.digP4) << 35;
  int64_t pressureVar1 = (var1 * var1 * static_cast<int64_t>(s_calibration.digP3)) >> 8;
  int64_t pressureVar2 = (var1 * static_cast<int64_t>(s_calibration.digP2)) << 12;
  var1 = pressureVar1 + pressureVar2;
  var1 = (((static_cast<int64_t>(1) << 47) + var1) * static_cast<int64_t>(s_calibration.digP1)) >> 33;

  if (var1 == 0) {
    return 0.0F;
  }

  int64_t pressure = 1048576 - adcPressure;
  pressure = (((pressure << 31) - var2) * 3125) / var1;
  var1 = (static_cast<int64_t>(s_calibration.digP9) * (pressure >> 13) * (pressure >> 13)) >> 25;
  var2 = (static_cast<int64_t>(s_calibration.digP8) * pressure) >> 19;
  pressure = ((pressure + var1 + var2) >> 8) + (static_cast<int64_t>(s_calibration.digP7) << 4);
  return static_cast<float>(pressure) / 256.0F;
}

float compensateHumidity(int32_t adcHumidity) {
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
  return static_cast<float>(value >> 12) / 1024.0F;
}

}  // namespace

void init() {
  s_initialized = false;
  Wire.begin();

  uint8_t chipId = 0;
  if (!readRegister(REG_CHIP_ID, chipId) || chipId != BME280_CHIP_ID || !writeRegister(REG_RESET, 0xB6)) {
    return;
  }

  delay(2);
  uint8_t status = 0;
  while (readRegister(REG_STATUS, status) && (status & 0x01U) != 0U) {
    delay(1);
  }

  if (!readCalibration()) {
    return;
  }

  // Match the previous default sampling: normal mode, x16 oversampling, filter off.
  if (!writeRegister(REG_CTRL_HUM, 0x05) || !writeRegister(REG_CONFIG, 0x00) || !writeRegister(REG_CTRL_MEAS, 0xB7)) {
    return;
  }

  delay(100);
  s_initialized = true;
  update();
}

void update() {
  if (!s_initialized) {
    return;
  }

  uint8_t data[8];
  if (!readRegisters(REG_DATA, data, sizeof(data))) {
    return;
  }

  int32_t adcPressure = (static_cast<int32_t>(data[0]) << 12) | (static_cast<int32_t>(data[1]) << 4) | (data[2] >> 4);
  int32_t adcTemp = (static_cast<int32_t>(data[3]) << 12) | (static_cast<int32_t>(data[4]) << 4) | (data[5] >> 4);
  int32_t adcHumidity = (static_cast<int32_t>(data[6]) << 8) | static_cast<int32_t>(data[7]);

  if (adcPressure == 0x80000 || adcTemp == 0x80000 || adcHumidity == 0x8000) {
    return;
  }

  float temperature = compensateTemperature(adcTemp);
  float pressure = compensatePressure(adcPressure) * 0.00750062F;
  float humidity = compensateHumidity(adcHumidity);

  s_temp = temperature;
  s_pres = pressure;
  s_hum = humidity;
}

float getTemp() {
  return s_temp;
}

float getHumidity() {
  return s_hum;
}

float getPres() {
  return s_pres;
}

int getRain() {
  return s_rain;
}

void setRain(int r) {
  s_rain = r;
}

}  // namespace BME280
