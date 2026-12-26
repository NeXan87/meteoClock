#include "helpers.h"

int clamp(int value, int min, int max) {
  if (value > max) {
    value = max;
  }
  if (value < min) {
    value = min;
  }
  return value;
}
