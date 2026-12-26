#pragma once

#include <stdint.h>

#include "drivers/button/button.h"

namespace ButtonAction {

/// Направление изменения настройки по клику кнопки.
enum class Direction : uint8_t {
  NONE,     ///< Событие не меняет значение.
  FORWARD,  ///< Один клик: следующее значение.
  BACKWARD  ///< Двойной клик: предыдущее значение.
};

/// Преобразует событие кнопки в общее направление изменения настройки.
/// @param event Событие кнопки.
/// @return Направление: SINGLE — вперёд, DOUBLE — назад, остальные — NONE.
Direction getDirection(Button::Event event);

}  // namespace ButtonAction