#pragma once

#include <stdint.h>

namespace PlotDisplay {

/// Очищает экран и отображает график, соответствующий режиму датчика.
/// @param mode Номер режима графика (от 1 до 8).
void redrawPlotDisplay(uint8_t mode);

}  // namespace PlotDisplay