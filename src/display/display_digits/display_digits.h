#pragma once

namespace DisplayDigits {

/// Загружает пользовательские символы шрифта цифр для выбранного размера.
/// @param isBig true, если нужны крупные цифры.
void loadChars(bool isBig);

/// Рисует цифру либо пустой разряд пользовательским шрифтом.
/// @param digit Цифра 0–9 или 10 для пустого разряда.
/// @param x Координата столбца.
/// @param y Координата строки.
/// @param isBig true, если нужны крупные цифры.
void drawDigit(int digit, int x, int y, bool isBig);

}  // namespace DisplayDigits