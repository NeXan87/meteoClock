#pragma once

#include <stdint.h>

// Макрос для подсчёта элементов массива
#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))

uint8_t transitionValue(uint8_t start, uint8_t target, unsigned long startMs, unsigned long now,
                        unsigned long durationMs);
