#include "./clock_settings_menu.h"

#include "display/clock_settings_menu/clock_settings_graphs.h"
#include "display/clock_settings_menu/clock_settings_screens.h"
#include "drivers/lcd/lcd.h"

namespace ClockSettingsMenu {

namespace {

namespace Graphs = ClockSettingsGraphs;
namespace Screens = ClockSettingsScreens;

/// Возвращает индекс графика, отображаемого в текущем режиме (0 — если графика нет).
uint8_t getCurrentGraphIndex(UI::Mode mode, const ClockSettingsView& view) {
  const bool isMenuGraphItem = mode == UI::Mode::Menu && Graphs::isGraphMenuItem(view.menuItem);
  if (mode == UI::Mode::GraphVisibility) {
    return view.graphVisibilityIndex;
  }
  if (isMenuGraphItem) {
    return Graphs::getGraphIndexFromMenuItem(view.menuItem);
  }
  return 0;
}

/// true, если текущий режим показывает состояние одного из графиков.
bool isGraphScreen(UI::Mode mode, const ClockSettingsView& view) {
  const bool isMenuGraphItem = mode == UI::Mode::Menu && Graphs::isGraphMenuItem(view.menuItem);
  return isMenuGraphItem || mode == UI::Mode::GraphVisibility;
}

}  // namespace

/// Подготавливает экран к отрисовке: очищает LCD при смене режима, содержимого экрана или состояния графика.
void beginFrame(UI::Mode mode, uint8_t screenItem, const ClockSettingsView& view) {
  // === ОТСЛЕЖИВАНИЕ СМЕНЫ ЭКРАНА ===
  static UI::Mode s_previousMode = UI::Mode::Menu;
  static uint8_t s_previousItem = 0xFF;  // пункт/уровень на экране при последней очистке; 0xFF — заведомо не совпадает
  static bool s_isPreviousGraphVisible = false;

  const uint8_t graphIndex = getCurrentGraphIndex(mode, view);
  const bool isGraphItem = isGraphScreen(mode, view);
  const bool isGraphVisible = isGraphItem && Graphs::isGraphVisible(view.visibleData, graphIndex);
  const bool isScreenChanged = s_previousMode != mode || s_previousItem != screenItem ||
                               (isGraphItem && s_isPreviousGraphVisible != isGraphVisible);
  if (isScreenChanged) {
    LCD::clear();
    s_previousItem = screenItem;
    s_previousMode = mode;
    s_isPreviousGraphVisible = isGraphVisible;
  }
}

// Экраны отдельных режимов реализованы в подмодулях graphs и screens.

/// Отрисовывает экран редактора видимости графика.
void drawGraphVisibility(const ClockSettingsView& view) {
  Graphs::drawGraphVisibility(view);
}

// Экран главного меню настроек.
void drawMenuScreen(const ClockSettingsView& view) {
  Screens::drawMenuScreen(view);
}

// Экран подтверждения сброса настроек.
void drawResetConfirm(const ClockSettingsView& view) {
  Screens::drawResetConfirm(view);
}

// Экран выбора привязки светодиода.
void drawLedModeScreen(const ClockSettingsView& view) {
  Screens::drawLedModeScreen(view);
}

// Экран настройки яркости LED/экрана.
void drawBrightnessScreen(const ClockSettingsView& view) {
  Screens::drawBrightnessScreen(view);
}

// Экран настройки порога ночного режима.
void drawBrightThresholdScreen(const ClockSettingsView& view) {
  Screens::drawBrightThresholdScreen(view);
}

// Экран коррекции температуры.
void drawTemperatureOffsetScreen(const ClockSettingsView& view) {
  Screens::drawTemperatureOffsetScreen(view);
}

// Экран настройки высоты над уровнем моря.
void drawAltitudeScreen(const ClockSettingsView& view) {
  Screens::drawAltitudeScreen(view);
}

}  // namespace ClockSettingsMenu
