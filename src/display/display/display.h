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

}  // namespace Display
