#pragma once
#include <Arduino.h>

#include "config.h"

namespace UI {

void init();
void tick();  // надо вызывать каждую итерацию цикла, обрабатывает нажатия

// доступ к текущему режиму
uint8_t currentMode();

}  // namespace UI
