#pragma once

namespace DisplayMode {

/// Переключает режим крупного отображения главного экрана на следующий доступный.
/// Пока CO2 недоступен (прогрев или датчика нет), режим CO2 пропускается,
/// чтобы клик не «терялся».
void cycleMainDisplayMode();

}  // namespace DisplayMode
