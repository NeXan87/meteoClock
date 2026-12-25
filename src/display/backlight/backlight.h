#pragma once

#include <stdint.h>

namespace Backlight {

/// Обновляет текущий уровень подсветки LCD и выполняет плавный переход к целевой яркости.
void update();

/// Устанавливает яркость подсветки LCD для выбранного режима.
/// @param percent Яркость в процентах (5–100).
/// @param isNight true для ночного режима.
void set(uint8_t percent, bool isNight);

/// Возвращает яркость подсветки LCD в процентах.
/// @param isNight true для ночного режима.
uint8_t get(bool isNight);

}  // namespace Backlight