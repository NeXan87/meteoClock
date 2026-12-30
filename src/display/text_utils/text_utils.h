#pragma once

#include <stdint.h>

namespace DisplayTextUtils {

/// Возвращает число символов десятичной записи целого числа, включая знак минус.
/// @param value Целое число.
/// @return Ширина числа в столбцах.
uint8_t getNumberWidth(int value);

/// Печатает число на LCD, дополняя слева пробелами до заданной ширины поля.
/// @param value Целое число.
/// @param width Минимальная ширина поля в столбцах.
void printPaddedNumber(int value, uint8_t width);

/// Заполняет диапазон столбцов одной строки пробелами (границы включительно); пустой диапазон пропускается.
/// @param startColumn Начальный столбец диапазона.
/// @param endColumn Конечный столбец диапазона.
/// @param row Строка.
void clearRowRange(int startColumn, int endColumn, int row);

/// Печатает двузначное число с ведущим нулём (05, 09, 42).
/// @param value Число 0-99.
void printTwoDigits(uint8_t value);

/// Выводит на LCD выбранный ответ «ДА» или «НЕТ».
/// @param isYes true для «ДА», false для «НЕТ».
void drawYesNo(bool isYes);

/// Печатает дату в формате ДД.ММ.ГГГГ.
/// @param day День месяца.
/// @param month Месяц.
/// @param year Полный год (например, 2026).
void printDate(uint8_t day, uint8_t month, uint16_t year);

}  // namespace DisplayTextUtils