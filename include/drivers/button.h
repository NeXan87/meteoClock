#pragma once

#include "config.h"

namespace Button {

/// Опрос кнопки и обновление состояния debounce и событий. Вызывать регулярно.
void tick();

/// Возвращает true один раз после распознавания одиночного клика.
bool isSingle();

/// Возвращает true один раз после распознавания двойного клика.
bool isDouble();

/// Возвращает true один раз после распознавания тройного клика.
bool isTriple();

/// Возвращает true один раз, когда кнопка удерживалась дольше BUTTON_TIMEOUT_MS.
bool isHolded();

}  // namespace Button
