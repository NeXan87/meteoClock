#include "drivers/button.h"

#include <Arduino.h>
#include "config.h"

namespace Button {

static bool s_initialized = false;
static bool s_isDebouncing = false;
static bool s_isPressed = false;
static bool s_isHoldTriggered = false;
static bool s_clickEventPending = false;
static bool s_holdEventPending = false;
static uint8_t s_clickCount = BUTTON_CLICK_COUNT_NONE;
static uint8_t s_lastClickCount = BUTTON_CLICK_COUNT_NONE;
static unsigned long s_buttonTimer = 0;

void tick() {
  if (!s_initialized) {
    pinMode(BTN_PIN, INPUT);
    s_initialized = true;
  }

  const unsigned long now = millis();
  const bool isPressed = digitalRead(BTN_PIN) == HIGH;

  if (isPressed && !s_isPressed) {
    if (!s_isDebouncing) {
      s_isDebouncing = true;
      s_buttonTimer = now;
    } else if (now - s_buttonTimer >= BUTTON_DEBOUNCE_MS) {
      s_isPressed = true;
      ++s_clickCount;
    }
  } else {
    s_isDebouncing = false;
  }

  if (!isPressed && s_isPressed) {
    s_isPressed = false;
    s_isHoldTriggered = false;
    s_buttonTimer = now;
  }

  if (s_isPressed && isPressed && !s_isHoldTriggered && now - s_buttonTimer >= BUTTON_TIMEOUT_MS) {
    s_isHoldTriggered = true;
    s_clickCount = BUTTON_CLICK_COUNT_NONE;
    s_holdEventPending = true;
    s_buttonTimer = now;
  }

  if (now - s_buttonTimer >= BUTTON_TIMEOUT_MS && s_clickCount != BUTTON_CLICK_COUNT_NONE) {
    s_lastClickCount = s_clickCount;
    s_clickCount = BUTTON_CLICK_COUNT_NONE;
    s_clickEventPending = true;
  }
}

Event getEvent() {
  if (s_holdEventPending) {
    s_holdEventPending = false;
    return Event::HOLD;
  }

  if (!s_clickEventPending) {
    return Event::NONE;
  }

  s_clickEventPending = false;
  switch (s_lastClickCount) {
  case BUTTON_CLICK_COUNT_SINGLE:
    return Event::SINGLE;
  case BUTTON_CLICK_COUNT_DOUBLE:
    return Event::DOUBLE;
  case BUTTON_CLICK_COUNT_TRIPLE:
    return Event::TRIPLE;
  default:
    return Event::NONE;
  }
}

bool isSingle() {
  if (s_clickEventPending && s_lastClickCount == BUTTON_CLICK_COUNT_SINGLE) {
    s_clickEventPending = false;
    return true;
  }
  return false;
}

bool isDouble() {
  if (s_clickEventPending && s_lastClickCount == BUTTON_CLICK_COUNT_DOUBLE) {
    s_clickEventPending = false;
    return true;
  }
  return false;
}

bool isTriple() {
  if (s_clickEventPending && s_lastClickCount == BUTTON_CLICK_COUNT_TRIPLE) {
    s_clickEventPending = false;
    return true;
  }
  return false;
}

bool isHolded() {
  if (s_holdEventPending) {
    s_holdEventPending = false;
    return true;
  }
  return false;
}

}  // namespace Button
