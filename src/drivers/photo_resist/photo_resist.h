#pragma once

#include <stdint.h>

namespace PhotoResist {

/// Обновляет состояние освещённости по фоторезистору; вызывать из loop().
void update();

/// Возвращает true, когда по фоторезистору определено состояние темноты.
bool isDark();

/// Возвращает true после первой выборки с фоторезистора.
bool isReady();

/// Возвращает сохранённый порог перехода в ночной режим.
uint16_t getThreshold();

/// Устанавливает порог перехода в ночной режим в допустимом диапазоне.
/// @param threshold Новый порог фоторезистора.
void setThreshold(uint16_t threshold);

}  // namespace PhotoResist