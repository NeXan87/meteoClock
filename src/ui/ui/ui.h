#pragma once
#include <Arduino.h>

namespace UI {

/**
 * Основные режимы работы UI. Значения неявные: сначала экраны данных
 * (Clock..GraphRainDay), затем сервисные экраны настроек. Режим не сохраняется
 * в EEPROM, поэтому номера значений можно менять свободно.
 */
enum class Mode : uint8_t {
  Clock,              // часы
  GraphCO2Hour,       // экран графика CO2, час
  GraphCO2Day,        // экран графика CO2, день
  GraphHumHour,       // экран графика влажности, час
  GraphHumDay,        // экран графика влажности, день
  GraphTempHour,      // экран графика температуры, час
  GraphTempDay,       // экран графика температуры, день
  GraphPressHour,     // экран графика давления, час
  GraphPressDay,      // экран графика давления, день
  GraphRainDay,       // экран графика осадков, день (почасового графика осадков нет)
  TimeSet,            // настройка времени и даты
  LED_Mode,           // выбор режима LED
  Brightness,         // настройка выбранной дневной или ночной яркости
  BrightThreshold,    // порог ночного режима
  TemperatureOffset,  // поправка температуры
  Altitude,           // высота над уровнем моря
  GraphVisibility,    // видимость выбранного графика
  ResetSettings,      // подтверждение сброса настроек к значениям по умолчанию
  Co2Calibration,     // режим калибровки CO2
  Menu                // главное меню
};

void update();  // надо вызывать каждую итерацию цикла, обрабатывает нажатия

// доступ к текущему режиму
uint8_t currentMode();

}  // namespace UI
