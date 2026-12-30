#pragma once

#include "ui/ui/ui.h"

namespace PlotDisplay {

/// Очищает экран и отображает график, соответствующий режиму экрана.
/// @param mode Режим-экран графика (Mode::GraphCO2Hour..Mode::GraphPressDay).
/// @param maxOnData Маска графиков с автоматическим масштабом.
void redrawPlotDisplay(UI::Mode mode, uint16_t maxOnData);

}  // namespace PlotDisplay