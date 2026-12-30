#pragma once

#include <stdint.h>

/// Циклически сдвигает value на step вперёд или назад с заворотом в границах [minValue, maxValue].
/// Вперёд: value >= maxValue -> minValue, иначе value + step.
/// Назад: value <= minValue -> maxValue, иначе value - step.
/// @param value Текущее значение.
/// @param minValue Нижняя граница (значение заворота назад).
/// @param maxValue Верхняя граница (значение заворота вперёд).
/// @param step Шаг изменения.
/// @param isForward true — шаг вперёд (увеличение), false — назад (уменьшение).
/// @return Новое значение в границах диапазона.
int16_t cycleValue(int16_t value, int16_t minValue, int16_t maxValue, int16_t step, bool isForward);

/// Сдвигает value на step с ограничением границами [minValue, maxValue]: у границы — заворот,
/// внутри диапазона — упор в границу без заворота (шаг не переносит значение через диапазон).
/// @param value Текущее значение.
/// @param minValue Нижняя граница (значение заворота назад).
/// @param maxValue Верхняя граница (значение заворота вперёд и предел упора).
/// @param step Шаг изменения.
/// @param isForward true — шаг вперёд (увеличение), false — назад (уменьшение).
/// @return Новое значение в границах диапазона.
int16_t steppedClampValue(int16_t value, int16_t minValue, int16_t maxValue, int16_t step, bool isForward);
