#pragma once

#include <stdint.h>

#include "logic/led_controller/led_controller.h"
#include "ui/clock_settings/clock_settings.h"
#include "ui/ui/ui.h"

namespace ClockSettingsMenu {

/// Вид состояния настроек, передаваемый модулям отрисовки (только чтение).
struct ClockSettingsView {
  UI::MenuMode menuItem;               ///< выбранный пункт меню
  LEDController::LEDBindMode ledItem;  ///< выбранный режим светодиода
  uint8_t graphVisibilityIndex;        ///< индекс графика в редакторе видимости
  uint16_t visibleData;                ///< маска видимости графиков
  uint16_t brightThresholdDraft;       ///< черновик порога ночного режима
  int8_t tempOffsetDraft;              ///< черновик поправки температуры
  int altitudeDraft;                   ///< черновик высоты над уровнем моря
  bool isResetYes;                     ///< на экране сброса выбрано «ДА»
};

/// true, если пункт меню относится к графикам измерений.
/// @param menuItem Проверяемый пункт меню.
bool isGraphMenuItem(UI::MenuMode menuItem);


/// Подготавливает экран к отрисовке: очищает LCD при смене режима, содержимого экрана
/// или состояния графика. Вызывать перед draw-функциями подмодулей graphs/menu.
/// @param mode Текущий режим UI.
/// @param screenItem Идентификатор содержимого экрана (выбранный пункт/значение).
/// @param view Снимок состояния настроек для отображения.
void beginFrame(UI::Mode mode, uint8_t screenItem, const ClockSettingsView& view);

/// Отрисовывает экран главного меню настроек.
void drawMenuScreen(const ClockSettingsView& view);

/// Отрисовывает экран редактора видимости графика.
void drawGraphVisibility(const ClockSettingsView& view);

/// Отрисовывает экран подтверждения сброса настроек.
void drawResetConfirm(const ClockSettingsView& view);

/// Отрисовывает экран выбора привязки светодиода.
void drawLedModeScreen(const ClockSettingsView& view);

/// Отрисовывает экран настройки яркости LED/экрана.
void drawBrightnessScreen(const ClockSettingsView& view);

/// Отрисовывает экран настройки порога ночного режима.
void drawBrightThresholdScreen(const ClockSettingsView& view);

/// Отрисовывает экран коррекции температуры.
void drawTemperatureOffsetScreen(const ClockSettingsView& view);

/// Отрисовывает экран настройки высоты над уровнем моря.
void drawAltitudeScreen(const ClockSettingsView& view);

}  // namespace ClockSettingsMenu