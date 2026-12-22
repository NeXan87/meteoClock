#pragma once

#include <stdint.h>

namespace PlotData {

/// Набор данных графика.
enum class PlotSeries : uint8_t {
  TEMP_HOUR,   ///< Почасовые значения температуры.
  TEMP_DAY,    ///< Суточные значения температуры.
  HUM_HOUR,    ///< Почасовые значения влажности.
  HUM_DAY,     ///< Суточные значения влажности.
  PRESS_HOUR,  ///< Почасовые значения давления.
  PRESS_DAY,   ///< Суточные значения давления.
  CO2_HOUR,    ///< Почасовые значения CO2.
  CO2_DAY      ///< Суточные значения CO2.
};

/// Инициализирует таймеры и очищает историю измерений.
void initPlotData();

/// Обновляет историю графиков по таймерам. Вызывать из loop() после обновления датчиков.
void updatePlotData();

/// Возвращает историю выбранного графика для чтения.
/// @param series Идентификатор набора данных.
const int* getPlotData(PlotSeries series);

}  // namespace PlotData