#pragma once
#include <Arduino.h>

#include "config.h"

namespace Display {

// Очистить экран
void clear();

// Создать настраиваемые символы (русские буквы, элементы графиков и прочие)
void createCustomChars();

/// Загружает в LCD пользовательские символы для построения графика.
void loadPlotChars();

// Обновление модуля (таймеры, автояркость и пр.)
void tick();

/// Устанавливает яркость LCD для выбранного режима.
/// @param brightness Яркость в процентах (5–100).
/// @param isNight true для ночного режима.
void setBrightness(uint8_t brightness, bool isNight);
/// Возвращает яркость LCD в процентах.
/// @param isNight true для ночного режима.
uint8_t getBrightness(bool isNight);

}  // namespace Display
