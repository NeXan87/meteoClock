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

// Сбросить состояние дисплея (для принудительной перерисовки)
void resetState();

}  // namespace Display
