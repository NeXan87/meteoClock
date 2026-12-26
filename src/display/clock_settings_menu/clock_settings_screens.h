#pragma once

#include "display/clock_settings_menu/clock_settings_menu.h"

namespace ClockSettingsScreens {

using ClockSettingsMenu::ClockSettingsView;

/// Отрисовывает экран главного меню настроек.
/// @param view Снимок состояния настроек для отображения.
void drawMenuScreen(const ClockSettingsView& view);

/// Отрисовывает экран подтверждения сброса настроек.
/// @param view Снимок состояния настроек для отображения.
void drawResetConfirm(const ClockSettingsView& view);

/// Отрисовывает экран выбора привязки светодиода.
/// @param view Снимок состояния настроек для отображения.
void drawLedModeScreen(const ClockSettingsView& view);

/// Отрисовывает экран настройки яркости LED/экрана.
/// @param view Снимок состояния настроек для отображения.
void drawBrightnessScreen(const ClockSettingsView& view);

/// Отрисовывает экран настройки порога ночного режима.
/// @param view Снимок состояния настроек для отображения.
void drawBrightThresholdScreen(const ClockSettingsView& view);

/// Отрисовывает экран коррекции температуры.
/// @param view Снимок состояния настроек для отображения.
void drawTemperatureOffsetScreen(const ClockSettingsView& view);

/// Отрисовывает экран настройки высоты над уровнем моря.
/// @param view Снимок состояния настроек для отображения.
void drawAltitudeScreen(const ClockSettingsView& view);

}  // namespace ClockSettingsScreens
