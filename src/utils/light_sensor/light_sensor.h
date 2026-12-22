#pragma once

namespace LightSensor {

/// Обновляет состояние освещённости по фоторезистору; вызывать из loop().
void update();

/// Возвращает true, когда по фоторезистору определено состояние темноты.
bool isDark();

/// Возвращает true после первой выборки с фоторезистора.
bool isReady();

}  // namespace LightSensor