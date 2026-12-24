#pragma once
#include <Arduino.h>

#include "config.h"

namespace Display {

// Очистить экран
void clear();

// Создать настраиваемые символы (русские буквы, индикаторы и прочие)
void createCustomChars();

/// Загружает в LCD пользовательские символы для построения графика.
void loadPlotChars();

// Обновление модуля (таймеры, автояркость и пр.)
void tick();

/// Устанавливает уровень яркости LCD: 1–10 (10–100%) для ручной настройки или 11 для авто.
/// @param brightness Уровень яркости LCD.
void setBrightness(uint8_t brightness);

/// Возвращает текущий уровень яркости LCD: 1–10 для ручной настройки или 11 для авто.
uint8_t getBrightness();

}  // namespace Display
