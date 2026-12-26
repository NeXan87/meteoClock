#pragma once

#include <stdint.h>

#include "display/main_display/main_display.h"

namespace SecondDots {

/// Возвращает состояние разделителя для секунды RTC.
/// @param seconds Секунда текущего времени RTC.
/// @return true в первой фазе секунды (SECOND_DOTS_PHASE_MS с момента её начала)
/// или при сбое RTC.
bool isOn(uint8_t seconds);

/// Отрисовывает разделитель времени при изменении секунды или разметки экрана.
/// @param mode Режим отображения главного экрана.
/// @param isBigDigits true, если на дисплее включены крупные цифры.
/// @param seconds Секунда текущего времени RTC.
void draw(UI::MainDisplayMode mode, bool isBigDigits, uint8_t seconds);

/// Сбрасывает кэш разделителя после очистки дисплея.
void resetState();

}  // namespace SecondDots