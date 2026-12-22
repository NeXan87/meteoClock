#pragma once
#include <Arduino.h>

#include "config.h"
#include "ui/time_set/time_set.h"

namespace Display {

// Очистить экран
void clear();

// Создать настраиваемые символы (русские буквы, индикаторы и прочие)
void createCustomChars();

/// Загружает в LCD пользовательские символы для построения графика.
void loadPlotChars();

// Основной рисунок и данные (главный экран)
void drawSensors();

/// Рисует одну цифру пользовательским шрифтом дисплея.
/// @param digit Значение цифры или 10 для пустого разряда.
/// @param x Координата столбца.
/// @param y Координата строки.
void drawDigit(int digit, int x, int y);

// Вспомогательные функции, используются внутри модуля
// (не экспортируются наружу)

// Обновление модуля (таймеры, автояркость и пр.)
void tick();

// Сбросить состояние дисплея (для принудительной перерисовки)
void resetState();

// Отрисовка меню
void drawMenu(uint8_t mode, uint8_t podMode, int visOnData);

/// Отрисовывает значения даты и времени и мигающее выбранное поле.
/// @param values Редактируемые значения.
/// @param field Поле, которое нужно подсвечивать миганием.
/// @param blinkOn true, когда выбранное поле должно отображаться.
void drawTimeDate(const TimeSet::TimeSetValues& values, TimeSet::TimeSetField field, bool blinkOn);

}  // namespace Display
