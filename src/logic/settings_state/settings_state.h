#pragma once

#include <stdint.h>

#include "display/main_display/main_display.h"

namespace SettingsState {

/// Загружает настройки из EEPROM и применяет их к драйверам и состоянию.
void init();

/// Запоминает оригиналы яркостей и порога и актуализирует черновики
/// перед входом в меню настроек (для предпросмотра и отмены правок).
void beginPreview();

/// Возвращает оригинальные значения яркостей и порога (выход без сохранения).
void restorePreviewSettings();

/// Возвращает все настройки к значениям по умолчанию (черновики, драйверы, режимы).
void applyDefaultSettings();

/// Применяет черновики к драйверам и сохраняет настройки в EEPROM.
void saveSettings();

/// Возвращает маску графиков, использующих автоматический масштаб.
uint16_t getMaxOnData();

/// Возвращает маску видимости графиков.
uint16_t getVisibleData();

/// Переключает видимость графика по индексу.
/// @param index Индекс бита в маске видимости.
void toggleGraphVisibility(uint8_t index);

/// Переключает автоматический масштаб графика по индексу.
/// @param index Индекс бита в маске масштаба.
void toggleGraphScale(uint8_t index);

/// Инвертирует режим крупных цифр и сразу сохраняет его в EEPROM.
void toggleBigDigits();

/// Возвращает выбранный режим крупного отображения.
UI::MainDisplayMode getMainDisplayMode();

/// Устанавливает режим крупного отображения.
/// @param mode Новый режим отображения.
void setMainDisplayMode(UI::MainDisplayMode mode);

/// Возвращает true, если включено отображение крупными цифрами.
bool isBigDigitsEnabled();

/// Возвращает черновик поправки температуры.
int8_t getTempOffsetDraft();

/// Сохраняет черновик поправки температуры.
/// @param offset Поправка, десятые доли °C.
void setTempOffsetDraft(int8_t offset);

/// Возвращает черновик высоты над уровнем моря.
int getAltitudeDraft();

/// Сохраняет черновик высоты над уровнем моря.
/// @param altitude Высота, м.
void setAltitudeDraft(int altitude);

/// Возвращает черновик порога ночного режима.
uint16_t getBrightThresholdDraft();

/// Сохраняет черновик порога ночного режима и сразу применяет его
/// к фоторезистору для предпросмотра.
/// @param threshold Новый порог.
void setBrightThresholdDraft(uint16_t threshold);

/// Возвращает true, если на экране подтверждения сброса выбрано «ДА».
bool isResetToDefaultsConfirmed();

/// Устанавливает выбор на экране подтверждения сброса настроек.
/// @param isConfirmed true — выбрано «ДА».
void setResetToDefaultsConfirmed(bool isConfirmed);

}  // namespace SettingsState
