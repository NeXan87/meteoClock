#include "./mhz19.h"

#if (CO2_SENSOR == 1)

#include <Arduino.h>
#include <SoftwareSerial.h>

namespace MHZ19 {

static SoftwareSerial s_serial(MHZ_TX, MHZ_RX);
static int co2Value = 0;
static unsigned long lastUpdate = 0;
static SensorStatus s_status = SensorStatus::WARMUP;  // текущий статус датчика

namespace {

const uint8_t READ_CO2_COMMAND = 0x86;
const uint8_t AUTO_CALIBRATION_COMMAND = 0x79;
const uint8_t AUTO_CALIBRATION_ENABLED = 0xA0;
const uint8_t COMMAND_LENGTH = 8;
const uint8_t RESPONSE_LENGTH = 9;

uint8_t getChecksum(const uint8_t* data, uint8_t length) {
  uint8_t sum = 0;
  for (uint8_t i = 1; i < length - 1; ++i) {
    sum += data[i];
  }
  return static_cast<uint8_t>(0xFF - sum + 1);
}
// Полностью опустошает буфер приёма: хвосты предыдущего ответа или ответ на
// служебную команду (ABC) смещают поток и ломают валидацию кадра.
void flushInput() {
  while (s_serial.available() > 0) {
    static_cast<void>(s_serial.read());
  }
}

void sendCommand(uint8_t command, uint8_t value) {
  flushInput();
  uint8_t data[COMMAND_LENGTH] = {0xFF, 0x01, command, value, 0x00, 0x00, 0x00, 0x00};
  s_serial.write(data, COMMAND_LENGTH);
  s_serial.write(getChecksum(data, COMMAND_LENGTH));
}

// Принимает кадр ответа датчика; возвращает число принятых байт (0..RESPONSE_LENGTH).
uint8_t readResponse(uint8_t* response) {
  uint8_t responseIndex = 0;
  const unsigned long startMs = millis();
  while (responseIndex < RESPONSE_LENGTH && millis() - startMs < MHZ_RESPONSE_TIMEOUT_MS) {
    if (s_serial.available() > 0) {
      response[responseIndex] = static_cast<uint8_t>(s_serial.read());
      ++responseIndex;
    }
  }
  return responseIndex;
}

int readCO2() {
  sendCommand(READ_CO2_COMMAND, 0);

  uint8_t response[RESPONSE_LENGTH];
  if (readResponse(response) != RESPONSE_LENGTH || response[0] != 0xFF || response[1] != READ_CO2_COMMAND ||
      response[RESPONSE_LENGTH - 1] != getChecksum(response, RESPONSE_LENGTH)) {
    return -1;
  }
  return (static_cast<int>(response[2]) * 256) + response[3];
}

}  // namespace

void init() {
  s_serial.begin(MHZ_BAUD_RATE);
  setAutoCalibration(false);
  s_status = SensorStatus::WARMUP;
  co2Value = readCO2();
  lastUpdate = millis();
}

int getCO2() {
  const bool isWarmupElapsed = millis() >= MHZ_WARMUP_TIME_MS;
  // Опрос идёт всегда, в том числе во время прогрева, чтобы показания
  // обновлялись; статус остаётся WARMUP до истечения времени прогрева.
  if (millis() - lastUpdate >= SENS_TIME) {
    const int value = readCO2();
    if (isWarmupElapsed) {
      // При ошибке чтения оставляем предыдущее корректное показание, но
      // переводим датчик в статус ERROR — сбой не должен выглядеть как прогрев.
      s_status = value >= 0 ? SensorStatus::OK : SensorStatus::ERROR;
      if (value >= 0) {
        co2Value = value;
      }
    }
    lastUpdate = millis();
  }
  if (!isWarmupElapsed) {
    return -1;  // датчик ещё прогревается, достоверных показаний нет
  }
  return co2Value;
}

SensorStatus getStatus() {
  return s_status;
}

void setAutoCalibration(bool isEnabled) {
  const uint8_t value = isEnabled ? AUTO_CALIBRATION_ENABLED : 0;
  sendCommand(AUTO_CALIBRATION_COMMAND, value);
  // Датчик отвечает на служебную команду кадром, который обязан прочитать:
  // необработанный ответ смещает поток и срывает следующий опрос CO2.
  uint8_t response[RESPONSE_LENGTH];
  static_cast<void>(readResponse(response));
}

}  // namespace MHZ19

#endif  // CO2_SENSOR == 1
