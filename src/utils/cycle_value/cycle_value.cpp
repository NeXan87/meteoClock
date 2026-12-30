#include "./cycle_value.h"

int16_t cycleValue(int16_t value, int16_t minValue, int16_t maxValue, int16_t step, bool isForward) {
  if (isForward) {
    if (value >= maxValue) {
      return minValue;
    }
    return (value + step);
  }
  if (value <= minValue) {
    return maxValue;
  }
  return (value - step);
}

int16_t steppedClampValue(int16_t value, int16_t minValue, int16_t maxValue, int16_t step, bool isForward) {
  if (isForward) {
    if (value >= maxValue) {
      return minValue;
    }
    const int16_t nextValue = (value + step);
    return nextValue > maxValue ? maxValue : nextValue;
  }
  if (value <= minValue) {
    return maxValue;
  }
  const int16_t nextValue = (value - step);
  return nextValue < minValue ? minValue : nextValue;
}
