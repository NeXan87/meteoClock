#pragma once

#include <stdint.h>

namespace Utils {

/// Выводит на LCD выбранный ответ «ДА» или «НЕТ».
/// @param isYes true для «ДА», false для «НЕТ».
void drawYesNo(bool isYes);

}  // namespace Utils

// Макрос для подсчёта элементов массива
#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))

uint8_t transitionValue(uint8_t start, uint8_t target, unsigned long startMs, unsigned long now,
                        unsigned long durationMs);
