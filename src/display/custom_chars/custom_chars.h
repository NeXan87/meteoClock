#pragma once

namespace CustomChars {

/// Загружает растры графика в слоты LCD 0–7.
void loadPlotChars();

/// Загружает набор растров для цифр выбранного размера в слоты LCD 0–5.
/// @param isBig true, если нужны крупные цифры.
void loadDigitChars(bool isBig);

}  // namespace CustomChars