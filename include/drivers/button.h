#pragma once

#include <stdint.h>

namespace Button {

enum class Event : uint8_t {
  NONE,    ///< No event.
  SINGLE,  ///< One short click.
  DOUBLE,  ///< Two clicks.
  TRIPLE,  ///< Three clicks.
  HOLD     ///< Long press.
};

/// Опрос кнопки и обновление состояния debounce и событий. Вызывать регулярно.
void tick();

/// Возвращает следующее распознанное событие кнопки и помечает его обработанным.
Event getEvent();

/// Возвращает true один раз после распознавания одиночного клика.
bool isSingle();

/// Возвращает true один раз после распознавания двойного клика.
bool isDouble();

/// Возвращает true один раз после распознавания тройного клика.
bool isTriple();

/// Возвращает true один раз, когда кнопка удерживалась дольше BUTTON_TIMEOUT_MS.
bool isHolded();

}  // namespace Button
