#include "./text_utils.h"

#include "display/rus_chars/rus_chars.h"
#include "drivers/lcd/lcd.h"

namespace DisplayTextUtils {

uint8_t getNumberWidth(int value) {
  uint8_t width = 1;
  int absoluteValue = value < 0 ? -value : value;
  while (absoluteValue >= 10) {
    absoluteValue /= 10;
    ++width;
  }
  if (value < 0) {
    ++width;
  }
  return width;
}

void printPaddedNumber(int value, uint8_t width) {
  uint8_t numberWidth = getNumberWidth(value);
  while (numberWidth < width) {
    LCD::printF(" ");
    ++numberWidth;
  }
  LCD::printInt(value);
}

void clearRowRange(int startColumn, int endColumn, int row) {
  if (startColumn > endColumn) {
    return;
  }
  LCD::setCursor(static_cast<uint8_t>(startColumn), static_cast<uint8_t>(row));
  for (int column = startColumn; column <= endColumn; ++column) {
    LCD::printF(" ");
  }
}

void printTwoDigits(uint8_t value) {
  if (value < 10) {
    LCD::printF("0");
  }
  LCD::printInt(value);
}

void drawYesNo(bool isYes) {
  if (isYes) {
    LCD::write(RUS::D);
    LCD::printF("A");
  } else {
    LCD::printF("HET");
  }
}

void printDate(uint8_t day, uint8_t month, uint16_t year) {
  printTwoDigits(day);
  LCD::printF(".");
  printTwoDigits(month);
  LCD::printF(".");
  LCD::printInt(year);
}

}  // namespace DisplayTextUtils