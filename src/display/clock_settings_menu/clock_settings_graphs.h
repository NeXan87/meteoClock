#pragma once

#include "display/clock_settings_menu/clock_settings_menu.h"

namespace ClockSettingsGraphs {

using ClockSettingsMenu::ClockSettingsView;

/// true, если пункт меню относится к графикам измерений.
/// @param menuItem Проверяемый пункт меню.
bool isGraphMenuItem(UI::MenuMode menuItem);

/// Возвращает индекс графика (бит маски видимости) по пункту меню графика.
/// @param menuItem Пункт меню из диапазона графиков.
uint8_t getGraphIndexFromMenuItem(UI::MenuMode menuItem);

/// true, если график с данным индексом включён в маске видимости.
/// @param visibleData Маска видимости графиков.
/// @param graphIndex Индекс графика (бит маски).
bool isGraphVisible(uint16_t visibleData, uint8_t graphIndex);

/// Выводит название датчика «ВЛАЖН.» (фрагмент для других экранов).
void drawHumidityName();

/// Выводит название датчика «ОСАДКИ» (фрагмент для других экранов).
void drawRainName();

/// Дополнение пункта меню для графиков: «ГРАФИКОВ:», единица измерения и период.
/// @param view Снимок состояния настроек (выбранный пункт — пункт графика).
void drawGraphMenuItemExtras(const ClockSettingsView& view);

/// Отрисовывает экран редактора видимости графика.
/// @param view Снимок состояния настроек для отображения.
void drawGraphVisibility(const ClockSettingsView& view);

}  // namespace ClockSettingsGraphs
