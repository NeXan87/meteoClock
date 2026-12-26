#pragma once

#include <stdint.h>

#include "display/main_display/main_display.h"
#include "drivers/button/button.h"
#include "ui/ui/ui.h"

// Тип живёт в namespace UI: так его использует clock_settings.cpp (UI::MenuMode).
namespace UI {

/**
 * Пункты главного меню настроек (s_menuItem в режиме Mode::Menu).
 * Порядок значений = порядок пунктов в меню, нумерация неявная с нуля.
 * Расширение: новый пункт вставляется в нужное место перечисления, для него
 * добавляются case в drawMenu() и обработку удержания в handleEvent() в
 * clock_settings.cpp. Пункты графиков должны оставаться непрерывным блоком;
 * Save и Exit находятся после него.
 */
enum class MenuMode : uint8_t {
  LedBrightDay,     // дневная яркость светодиода
  LedBrightNight,   // ночная яркость светодиода
  LcdBrightDay,     // дневная яркость экрана
  LcdBrightNight,   // ночная яркость экрана
  BrightThreshold,  // порог ночного режима по фоторезистору
  LedMode,          // режим светодиода — переход в Mode::LED_Mode
  TimeDate,         // настройка времени и даты
  Altitude,  // высота над уровнем моря (для расчёта прогноза осадков)
  TemperatureOffset,  // компенсация нагрева датчика
  GraphCO2Hour,       // видимость графика CO2, час — бит 0 маски видимости
  GraphCO2Day,        // видимость графика CO2, день — бит 1 маски видимости
  GraphHumHour,  // видимость графика влажности, час — бит 2 маски видимости
  GraphHumDay,  // видимость графика влажности, день — бит 3 маски видимости
  GraphTempHour,  // видимость графика температуры, час — бит 4 маски видимости
  GraphTempDay,  // видимость графика температуры, день — бит 5 маски видимости
  GraphPressHour,  // видимость графика давления, час — бит 6 маски видимости
  GraphPressDay,  // видимость графика давления, день — бит 7 маски видимости
  GraphRainDay,  // видимость графика осадков, день — бит 8 маски видимости (почасового нет)
  ResetSettings,  // сброс всех настроек к значениям по умолчанию (с подтверждением)
  Save,  // сохранить настройки и выйти
  Exit   // выход без сохранения
};

}  // namespace UI

namespace ClockSettings {

/// Загружает настройки отображения и графиков из EEPROM.
void initClockSettings();

/// Завершает меню настроек по таймауту бездействия.
/// @param mode Текущий режим UI; переводится в часы при таймауте.
/// @return true, если режим был изменён.
bool updateClockSettings(UI::Mode& mode);

/// Возвращает маску графиков, использующих автоматический масштаб.
uint16_t getMaxOnData();

/// Возвращает маску видимости графиков.
uint16_t getVisibleData();

/// Возвращает выбранный режим крупного отображения.
UI::MainDisplayMode getMainDisplayMode();

/// Возвращает true, если включено отображение крупными цифрами.
bool isBigDigitsEnabled();

/// Устанавливает режим крупного отображения.
/// @param mode Новый режим отображения.
void setMainDisplayMode(UI::MainDisplayMode mode);

/// Переключает видимость графика по индексу.
/// @param index Индекс бита в маске видимости.
void toggleGraphVisibility(uint8_t index);

/// Переключает автоматический масштаб графика по индексу.
/// @param index Индекс бита в маске масштаба.
void toggleGraphScale(uint8_t index);

/// Инвертирует режим крупных цифр и сразу сохраняет его в EEPROM.
void toggleBigDigits();

/// Сохраняет настройки экрана, графиков и светодиода в EEPROM.
void saveClockSettings();

/// Входит в меню настроек с выбранным пунктом яркости светодиода.
void openMenu();

/// Обрабатывает событие кнопки в меню или экране настроек.
/// @param event Распознанное событие кнопки.
/// @param mode Текущий режим UI; изменяется при переходе или выходе из настроек.
/// @return true, если состояние настроек изменилось и экран нужно обновить.
bool handleEvent(Button::Event event, UI::Mode& mode);

/// Отрисовывает меню настроек или один из его экранов.
/// @param mode Текущий режим UI.
void draw(UI::Mode mode);

}  // namespace ClockSettings