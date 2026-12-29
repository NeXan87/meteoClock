#pragma once

namespace RainForecast {

/// Инициализирует модуль прогноза осадков (сброс истории тренда).
void init();

/// Устанавливает высоту над уровнем моря для приведения давления (алгоритм Замбретти).
/// @param meters Высота в метрах, ограничивается ALTITUDE_MIN/ALTITUDE_MAX.
void setAltitude(int meters);

/// Возвращает текущую высоту над уровнем моря, м.
int getAltitude();

/// Обновляет прогноз осадков по таймеру (точки тренда каждые RAIN_FORECAST_INTERVAL_MS).
void update();

/// Возвращает последний прогноз осадков в процентах (0 — ясно, 100 — осадки очень вероятны).
int getRainForecast();

/// Возвращает, был ли рассчитан хотя бы один прогноз осадков.
bool isForecastReady();

}  // namespace RainForecast
