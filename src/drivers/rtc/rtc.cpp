#include "./rtc.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

namespace RTC {

static uint8_t s_hrs = 0;
static uint8_t s_mins = 0;
static uint8_t s_secs = 0;
// Дата по умолчанию — 01.01.2000, как в прежней реализации на RTClib.
static CalendarDate s_date = {RTC_DAY_MIN, RTC_MONTH_MIN, RTC_YEAR_BASE};
static unsigned long s_lastTickMs = 0;
static bool s_isReady = false;

// BCD-арифметика по datasheet DS3231: сдвиг на полубайт, маска 0x0F и коэффициент 6 —
// часть формул перевода и проверки, а не параметры.
static uint8_t bcd2bin(uint8_t value) {
  return static_cast<uint8_t>(value - (6 * (value >> 4)));
}

static uint8_t bin2bcd(uint8_t value) {
  return static_cast<uint8_t>(value + (6 * (value / 10)));
}

// Оба полубайта BCD-байта обязаны быть десятичными цифрами.
static bool isBcdValid(uint8_t value) {
  const bool isHighNibbleValid = (value >> 4) <= 9;
  const bool isLowNibbleValid = (value & 0x0F) <= 9;
  return isHighNibbleValid && isLowNibbleValid;
}

static bool readRegisters(uint8_t reg, uint8_t* data, uint8_t length) {
  Wire.beginTransmission(RTC_I2C_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(0U) != 0) {
    return false;
  }

  // requestFrom вернул length — значит, ровно столько байт уже лежит в буфере Wire.
  if (Wire.requestFrom(static_cast<uint8_t>(RTC_I2C_ADDRESS), length) != length) {
    return false;
  }

  for (uint8_t i = 0; i < length; ++i) {
    data[i] = static_cast<uint8_t>(Wire.read());
  }
  return true;
}

static bool readRegister(uint8_t reg, uint8_t& value) {
  return readRegisters(reg, &value, 1);
}

static bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(RTC_I2C_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

// Общий предикат диапазонов календаря — для прочитанных и записываемых значений.
static bool isCalendarValid(uint8_t hours, uint8_t minutes, uint8_t seconds, const CalendarDate& date) {
  const bool isTimeValid =
      hours < RTC_HOURS_PER_DAY && minutes < RTC_MINUTES_PER_HOUR && seconds < RTC_SECONDS_PER_MINUTE;
  const bool isDateValid = date.day >= RTC_DAY_MIN && date.day <= RTC_DAY_MAX && date.month >= RTC_MONTH_MIN &&
                           date.month <= RTC_MONTH_MAX && date.year >= RTC_YEAR_BASE && date.year <= RTC_YEAR_MAX;
  return isTimeValid && isDateValid;
}

// Читает время из RTC. При невалидных данных (сбой I2C, ошибка BCD, выход за диапазон)
// возвращает false, не трогая последнее корректное состояние времени.
static bool readTime() {
  // Блок регистров DS3231: 0 - секунды, 1 - минуты, 2 - часы, 3 - день недели (не
  // отслеживается), 4 - число, 5 - месяц, 6 - год от RTC_YEAR_BASE.
  uint8_t data[RTC_TIME_REGISTER_COUNT];
  if (!readRegisters(RTC_REG_TIME, data, RTC_TIME_REGISTER_COUNT)) {
    return false;
  }

  // Каждое поле проверяется на корректность BCD (оба полубайта — десятичные цифры)
  // и декодируется в двоичный код.
  uint8_t decoded[RTC_TIME_REGISTER_COUNT];
  for (uint8_t i = 0; i < RTC_TIME_REGISTER_COUNT; ++i) {
    const bool isFieldBcdValid = isBcdValid(data[i]);
    if (!isFieldBcdValid) {
      return false;
    }
    decoded[i] = bcd2bin(data[i]);
  }

  // Данные в 12-часовом режиме нечитаемы: ожидаем 24-часовой.
  const bool is24HourMode = (data[2] & RTC_HOURS_MODE_12_MASK) == 0U;
  if (!is24HourMode) {
    return false;
  }

  CalendarDate readDate = {};
  readDate.day = decoded[4];
  readDate.month = decoded[5];
  readDate.year = static_cast<uint16_t>(RTC_YEAR_BASE + decoded[6]);
  const uint8_t readHrs = decoded[2];
  const uint8_t readMins = decoded[1];
  const uint8_t readSecs = decoded[0];

  const bool isReadValid = isCalendarValid(readHrs, readMins, readSecs, readDate);
  if (!isReadValid) {
    return false;
  }

  s_hrs = readHrs;
  s_mins = readMins;
  s_secs = readSecs;
  s_date = readDate;
  return true;
}

// Записывает блок даты и времени (24-часовой режим) и сбрасывает бит OSF в регистре
// состояния — признак останова осциллятора после потери питания (поведение RTClib::adjust).
static bool writeDateTime(uint8_t hours, uint8_t minutes, uint8_t seconds, const CalendarDate& date) {
  // Блок регистров в том же порядке, что при чтении; день недели не отслеживается.
  uint8_t data[RTC_TIME_REGISTER_COUNT];
  data[0] = seconds;
  data[1] = minutes;
  data[2] = hours;
  data[3] = RTC_WEEKDAY_NONE;
  data[4] = date.day;
  data[5] = date.month;
  data[6] = static_cast<uint8_t>(date.year - RTC_YEAR_BASE);

  Wire.beginTransmission(RTC_I2C_ADDRESS);
  Wire.write(RTC_REG_TIME);
  // Перевод в BCD в цикле: одна копия формулы вместо семи встроенных.
  for (const uint8_t value : data) {
    const uint8_t bcdValue = bin2bcd(value);
    Wire.write(bcdValue);
  }
  if (Wire.endTransmission() != 0) {
    return false;
  }

  uint8_t status = 0;
  if (!readRegister(RTC_REG_STATUS, status)) {
    return false;
  }
  const uint8_t clearedStatus = static_cast<uint8_t>(status & ~RTC_STATUS_OSF_MASK);
  return writeRegister(RTC_REG_STATUS, clearedStatus);
}

void init() {
  Wire.begin();
  s_isReady = readTime();
}

void update() {
  const unsigned long tickMs = millis();

  if (!s_isReady) {
    // Автовосстановление: повторяем подключение не чаще RTC_RETRY_INTERVAL_MS.
    if (tickMs - s_lastTickMs < RTC_RETRY_INTERVAL_MS) {
      return;
    }
    s_lastTickMs = tickMs;
    Wire.begin();
    s_isReady = readTime();
    return;
  }

  if (tickMs - s_lastTickMs < CLOCK_TICK_INTERVAL_MS) {
    return;
  }
  s_lastTickMs = tickMs;

  if (!readTime()) {
    s_isReady = false;
  }
}

bool isReady() {
  return s_isReady;
}

int getHours() {
  return s_hrs;
}
int getMinutes() {
  return s_mins;
}
int getSeconds() {
  return s_secs;
}

CalendarDate getDate() {
  // Дата берётся из кэша, обновляемого в update(): лишняя транзакция I2C не нужна.
  return s_date;
}

void setDateTime(uint8_t hours, uint8_t minutes, uint8_t seconds, const CalendarDate& date) {
  const bool isInputValid = isCalendarValid(hours, minutes, seconds, date);
  if (!isInputValid) {
    return;
  }

  // Пишем даже при s_isReady == false: сбойные регистры (12-часовой режим после чужой
  // прошивки, порча при разряде батареи) иначе не исправить — чтение их отклоняет.
  // Успешная транзакция записи сама подтверждает наличие устройства.
  const bool isWritten = writeDateTime(hours, minutes, seconds, date);
  s_isReady = isWritten;
  if (!isWritten) {
    // Запись не прошла — связи с RTC нет, восстановлением займётся update().
    return;
  }

  s_hrs = hours;
  s_mins = minutes;
  s_secs = seconds;
  s_date = date;
}

}  // namespace RTC
