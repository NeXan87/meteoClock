#pragma once

namespace RainForecast {

/// Инициализирует историю давления для расчёта прогноза осадков.
void initRainForecast();

/// Обновляет прогноз осадков по таймеру.
void updateRainForecast();

/// Возвращает последнее рассчитанное значение прогноза осадков в процентах.
int getRainForecast();

}  // namespace RainForecast