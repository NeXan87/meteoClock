#pragma once

#include "ui/enums.h"

namespace PlotDisplay {

/// Очищает экран и отображает график, соответствующий режиму экрана.
/// @param mode Режим-экран графика (Mode::GraphCO2Hour..Mode::GraphPressDay).
void redrawPlotDisplay(UI::Mode mode);

}  // namespace PlotDisplay