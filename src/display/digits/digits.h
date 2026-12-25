#pragma once

namespace DisplayDigits {

/// Код пустого разряда для draw().
static constexpr int DIGIT_EMPTY = 10;

/// Рисует цифру либо пустой разряд пользовательским шрифтом.
/// @param digit Цифра 0–9 или 10 для пустого разряда.
/// @param x Координата столбца.
/// @param y Координата строки.
/// @param isBig true, если нужны крупные цифры.
void draw(int digit, int x, int y, bool isBig);

}  // namespace DisplayDigits
