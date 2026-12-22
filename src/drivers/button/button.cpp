#include "drivers/button/button.h"

#include <Arduino.h>
#include "config.h"

namespace Button {

static bool s_initialized = false;
static bool s_idleLevel = false;
static bool s_rawPressed = false;
static bool s_isPressed = false;
static bool s_isHoldTriggered = false;
static bool s_clickEventPending = false;
static bool s_holdEventPending = false;
static uint8_t s_clickCount = BUTTON_CLICK_COUNT_NONE;
static uint8_t s_lastClickCount = BUTTON_CLICK_COUNT_NONE;
static unsigned long s_rawStateTimer = 0;
static unsigned long s_pressTimer = 0;
static unsigned long s_clickTimer = 0;

void tick() {
  if (!s_initialized) {
    pinMode(BTN_PIN, INPUT);
    s_idleLevel = digitalRead(BTN_PIN) == HIGH;
    s_initialized = true;
  }

  const unsigned long now = millis();
  const bool isPressed = (digitalRead(BTN_PIN) == HIGH) != s_idleLevel;

  if (isPressed != s_rawPressed) {
    s_rawPressed = isPressed;
    s_rawStateTimer = now;
  }

  if (s_rawPressed != s_isPressed && now - s_rawStateTimer >= BUTTON_DEBOUNCE_MS) {
    s_isPressed = s_rawPressed;
    if (s_isPressed) {
      s_pressTimer = s_rawStateTimer;
      if (s_clickCount < BUTTON_CLICK_COUNT_TRIPLE) {
        ++s_clickCount;
      }
    } else {
      s_isHoldTriggered = false;
      s_clickTimer = now;
    }
  }

  if (s_isPressed && s_rawPressed && !s_isHoldTriggered && now - s_pressTimer >= BUTTON_TIMEOUT_MS) {
    s_isHoldTriggered = true;
    s_clickCount = BUTTON_CLICK_COUNT_NONE;
    s_clickEventPending = false;
    s_holdEventPending = true;
  }

  // Не завершаем серию, пока не закончилась фильтрация нового фронта.
  if (!s_rawPressed && !s_isPressed && s_clickCount != BUTTON_CLICK_COUNT_NONE &&
      now - s_clickTimer >= BUTTON_CLICK_SEQUENCE_TIMEOUT_MS) {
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
