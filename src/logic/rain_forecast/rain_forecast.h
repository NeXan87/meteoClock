#pragma once

namespace RainForecast {

/// Инициализирует историю давления для расчёта прогноза осадков.
void init();

/// Обновляет прогноз осадков по таймеру.
void update();

/// Возвращает последнее рассчитанное значение прогноза осадков в процентах.
int getRainForecast();

}  // namespace RainForecast
