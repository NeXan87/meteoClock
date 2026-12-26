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
  CO2_DAY,     ///< Суточные значения CO2.
  RAIN_DAY     ///< Суточные значения прогноза осадков (почасового ряда нет).
};

/// Тип элемента хранимого ряда графика.
enum class PlotValueType : uint8_t {
  INT8,   ///< Знаковое 8-битное значение.
  UINT8,  ///< Беззнаковое 8-битное значение.
  INT16   ///< Знаковое 16-битное значение.
};

/// Представление ряда графика с его фактической шириной элемента.
struct PlotDataView {
  const void* data;
  PlotValueType valueType;
};

/// Инициализирует таймеры и очищает историю измерений.
void init();

/// Обновляет историю графиков по таймерам. Вызывать из loop() после обновления датчиков.
void update();

/// Возвращает представление истории выбранного графика для чтения.
/// @param series Идентификатор набора данных.
PlotDataView getPlotData(PlotSeries series);

/// Возвращает значение точки из представления ряда.
/// @param plotData Представление ряда графика.
/// @param index Индекс точки.
int16_t getPlotValue(const PlotDataView& plotData, uint8_t index);

}  // namespace PlotData
