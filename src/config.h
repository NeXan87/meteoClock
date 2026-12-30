#pragma once

// Конфигурационный заголовок для проекта "Домашняя метеостанция"
// Все константы описаны комментариями и используют директиву #define,
// как требуется по задаче.

// ================= ОТЛАДКА =================

#define DEBUG       0       // вывод отладочных сообщений на экран
#define SERIAL_BAUD 115200  // скорость последовательного порта

// ================= BUTTON =================

#define BTN_PIN                          4    // пин кнопки
#define BUTTON_DEBOUNCE_MS               20   // фильтр сигнала тач-модуля
#define BUTTON_TIMEOUT_MS                500  // порог распознавания длительного нажатия
#define BUTTON_CLICK_SEQUENCE_TIMEOUT_MS 800  // ожидание следующего клика в серии
#define BUTTON_CLICK_COUNT_NONE          0    // нет зарегистрированных кликов
#define BUTTON_CLICK_COUNT_SINGLE        1    // один клик
#define BUTTON_CLICK_COUNT_DOUBLE        2    // два клика
#define BUTTON_CLICK_COUNT_TRIPLE        3    // три клика

// ================= PHOTO RESIST =================

#define PHOTO_RESIST_PIN               A3    // аналоговый вход фоторезистора (A3)
#define PHOTO_RESIST_THRESHOLD         250   // порог фоторезистора (0-1023)
#define PHOTO_RESIST_THRESHOLD_MIN     10    // минимальный настраиваемый порог ночного режима
#define PHOTO_RESIST_THRESHOLD_MAX     500   // максимальный настраиваемый порог ночного режима
#define PHOTO_RESIST_THRESHOLD_STEP    10    // шаг изменения порога ночного режима
#define PHOTO_RESIST_HYSTERESIS        50    // гистерезис для автоматической яркости
#define PHOTO_RESIST_CHECK_INTERVAL_MS 2000  // интервал проверки освещённости (мс)
#define BRIGHT_PWM_MAX                 255   // 100% яркости в PWM
#define BRIGHT_PERCENT_MAX             100   // максимальная яркость в процентах
#define BRIGHT_PERCENT_STEP            5     // шаг настройки в процентах
#define LED_BRIGHT_PERCENT_MIN         0     // полное выключение LED
#define LCD_BRIGHT_PERCENT_MIN         5     // минимальная яркость LCD
#define BRIGHT_DAY_DEFAULT             100   // дневная яркость по умолчанию, %
#define LED_BRIGHT_NIGHT_DEFAULT       0     // ночная яркость LED по умолчанию, %
#define LCD_BRIGHT_NIGHT_DEFAULT       5     // ночная яркость LCD по умолчанию, %

// ================= LED =================

#define LED_MODE              0    // 0 - общий катод, 1 - общий анод
#define LED_COM               7    // общий вывод RGB (анод/катод в зависимости от LED_MODE)
#define LED_COM_LEVEL_HIGH    255  // высокий уровень общего вывода (питание при общем аноде)
#define LED_R                 9    // PWM-пин канала красного
#define LED_G                 6    // PWM-пин канала зелёного
#define LED_B                 5    // PWM-пин канала синего
#define LED_BLINK_INTERVAL_MS 500  // интервал мигания светодиода (мс)
#define LED_ORANGE_GREEN_NUM  70   // числитель доли зелёного канала оранжевого цвета (#FF4600)
#define LED_ORANGE_GREEN_DEN  255  // знаменатель доли зелёного канала оранжевого цвета

// ================= LCD =================

#define BACKLIGHT              10    // пин управления подсветкой LCD (может быть PWM)
#define DISPLAY_ADDR           0x27  // адрес I2C адаптера экрана
#define LCD_COLS               20    // количество столбцов LCD
#define LCD_ROWS               4     // количество строк LCD
#define LCD_PLOT_COLUMN        15    // колонка, где рисуется указатель/правая область графика
#define LCD_VALUE_COLUMN       16    // колонка, где выводятся числовые значения справа
#define LCD_PRINTF_BUFFER      32    // размер буфера для форматированного вывода printf
#define LCD_PLOT_FIELD_WIDTH   4     // ширина поля значения в области графика при крупных цифрах
#define LCD_VALUE_MAX_DIGITS   4     // максимум разрядов значения на полноэкранном экране (CO2 до 5000)
#define LCD_VALUE_FIELD_DIGITS 3     // число разрядов поля значения (влажность, давление)
#define LCD_DIGIT_STEP_COLUMNS 4     // шаг разрядов цифр (крупных и малых) в колонках
#define CO2_WARMUP_PHASES      6     // число фаз ping-pong анимации прогрева CO2 (0, 1, 2, 3, 2, 1)
#define CO2_WARMUP_DIGITS      4     // число разрядов анимации прогрева CO2
#define BRIGHT_TRANSITION_MS   300   // длительность плавного перехода яркости по датчику, мс

// ================= MH-Z19 =================

#define CO2_SENSOR              1                       // 1 - поддержка MH-Z19, 0 - без CO2
#define MHZ_RX                  2                       // RX для MH-Z19 (SoftwareSerial)
#define MHZ_TX                  3                       // TX для MH-Z19 (SoftwareSerial)
#define MHZ_BAUD_RATE           9600                    // скорость UART MH-Z19
#define MHZ_RESPONSE_TIMEOUT_MS 1100                    // максимальное ожидание ответа MH-Z19
#define MHZ_WARMUP_TIME_MS      (10UL * 60UL * 1000UL)  // время прогрева MH-Z19, пока не истекло, getCO2() даёт -1
#define MHZ_WARMUP_ANIM_STEP_MS 200                     // период смены кадра анимации прогрева CO2 на экране

// ================= CO2 CALIBRATION =================

#define CO2_CALIBRATION_DURATION_MS (30UL * 60UL * 1000UL)  // длительность временной автокалибровки ABC
#define CO2_CALIBRATION_MIN_PPM     400                     // нижняя граница рабочего диапазона датчика
#define CO2_CALIBRATION_MAX_PPM     5000                    // верхняя граница рабочего диапазона датчика

// ================= BME280 =================

#define BME280_I2C_ADDRESS               0x76       // адрес датчика (0x76 или 0x77)
#define BME280_CHIP_ID                   0x60       // ожидаемый идентификатор BME280
#define BME280_RESET_COMMAND             0xB6       // команда программного сброса
#define BME280_RESET_DELAY_MS            2          // ожидание после сброса, мс
#define BME280_CALIBRATION_POLL_DELAY_MS 1          // пауза между проверками калибровки, мс
#define BME280_STARTUP_DELAY_MS          100        // ожидание первого измерения, мс
#define BME280_MAX_READ_FAILURES         3          // число подряд неудачных чтений до перевода датчика в отказ
#define BME280_REINIT_DELAY_MS           1000       // пауза перед повторной попыткой инициализации после отказа
#define BME280_POLL_INTERVAL_MS          SENS_TIME  // период опроса датчика, мс
#define BME280_MMHG_PER_PA_NUM           75         // числитель коэффициента перевода давления из Па в мм рт. ст.
#define BME280_MMHG_PER_PA_DEN           10000      // знаменатель коэффициента перевода давления из Па в мм рт. ст.

#define BME280_REG_CALIB_T_P 0x88  // начало блока калибровки температуры и давления
#define BME280_REG_CHIP_ID   0xD0  // регистр идентификатора микросхемы
#define BME280_REG_RESET     0xE0  // регистр программного сброса
#define BME280_REG_CALIB_H2  0xE1  // начало блока калибровки влажности
#define BME280_REG_CTRL_HUM  0xF2  // регистр настройки измерения влажности
#define BME280_REG_STATUS    0xF3  // регистр состояния измерения и калибровки
#define BME280_REG_CTRL_MEAS 0xF4  // регистр режима и oversampling
#define BME280_REG_CONFIG    0xF5  // регистр фильтрации и ожидания
#define BME280_REG_DATA      0xF7  // начало блока измеренных данных

#define BME280_STATUS_CALIBRATING_MASK  0x01     // бит копирования коэффициентов калибровки
#define BME280_CTRL_HUM_VALUE           0x05     // передискретизация влажности x16
#define BME280_CONFIG_VALUE             0x00     // фильтр выключен
#define BME280_CTRL_MEAS_VALUE          0xB7     // непрерывный режим, температура и давление x16
#define BME280_RAW_PRESSURE_DISABLED    0x80000  // признак отключённого измерения давления
#define BME280_RAW_TEMPERATURE_DISABLED 0x80000  // признак отключённого измерения температуры
#define BME280_RAW_HUMIDITY_DISABLED    0x8000   // признак отключённого измерения влажности

// ================= CLOCK =================

#define CLOCK_TICK_INTERVAL_MS  1000  // период синхронизации времени с RTC
#define RTC_RETRY_INTERVAL_MS   5000  // период повтора подключения при сбое связи с RTC
#define RTC_I2C_ADDRESS         0x68  // адрес DS3231 на шине I2C
#define RTC_REG_TIME            0x00  // регистр секунд — начало блока даты и времени
#define RTC_REG_STATUS          0x0F  // регистр состояния
#define RTC_TIME_REGISTER_COUNT 7     // число регистров в блоке даты и времени, байт
#define RTC_STATUS_OSF_MASK     0x80  // бит OSF: осциллятор останавливался после потери питания
#define RTC_HOURS_MODE_12_MASK  0x40  // бит 12-часового режима в регистре часов
#define RTC_WEEKDAY_NONE        0     // запись в неиспользуемый регистр дня недели
#define RTC_HOURS_PER_DAY       24    // граница валидности часов, прочитанных из RTC
#define RTC_MINUTES_PER_HOUR    60    // граница валидности минут, прочитанных из RTC
#define RTC_SECONDS_PER_MINUTE  60    // граница валидности секунд, прочитанных из RTC
#define RTC_YEAR_BASE           2000  // база года: регистр DS3231 хранит две цифры от 2000
#define RTC_YEAR_MAX            2099  // максимальный валидный год
#define RTC_DAY_MIN             1     // минимальный валидный день месяца
#define RTC_DAY_MAX             31    // максимальный валидный день месяца
#define RTC_MONTH_MIN           1     // минимальный валидный месяц
#define RTC_MONTH_MAX           12    // максимальный валидный месяц

// ================= SECOND DOTS =================

#define SECOND_DOTS_PHASE_MS 500  // длительность одной фазы разделителя времени, мс

// ================= LCD CHARACTERS =================

#define LCD_CHAR_DOT_BIG             223         // крупная точка разделителя времени
#define LCD_CHAR_SPACE               32          // пробел
#define LCD_CHAR_COLON               58          // двоеточие разделителя времени
#define LCD_CHAR_DOT                 46          // точка — разделитель десятых на малых цифрах
#define LCD_CHAR_DECIMAL_BIG         1           // слот пользовательского символа крупной точки (полоса)
#define LCD_CHAR_DIAGONAL_UP         4           // слот диагонали «/» знака % крупного шрифта
#define LCD_CHAR_DIAGONAL_DOWN       5           // слот диагонали «\» знака % крупного шрифта
#define LCD_CHAR_SMALL_DIAGONAL_UP   6           // слот диагонали «/» знака % при малом шрифте
#define LCD_CHAR_SMALL_DIAGONAL_DOWN 7           // слот диагонали «\» знака % при малом шрифте
#define LCD_CHAR_PLOT_MARKER         0           // слот точки-маркера на шкале графика
#define LCD_CHAR_ARROW_RIGHT         0b01011110  // стрелка «→» (0x5E) — индикатор авто-масштаба графика
#define LCD_CHAR_PLOT_AXIS           209         // символ «б» (0xD1) ROM A00 — вертикальная ось графика
#define LCD_CHAR_PLOT_FULL           255         // полностью залитая ячейка столбика графика
#define LCD_CHAR_PLOT_EMPTY          16          // пустая ячейка столбика графика

// ================= SENSOR LOGIC =================

#define SENS_TIME           10000  // частота опроса датчиков
#define TEMP_OFFSET_DEFAULT (-50)  // поправка температуры по умолчанию, в десятых °C
#define TEMP_OFFSET_MIN     (-90)  // минимальная поправка, в десятых °C
#define TEMP_OFFSET_MAX     90     // максимальная поправка, в десятых °C
#define TEMP_OFFSET_STEP    5      // шаг поправки, в десятых °C
#define LCD_DEGREE_CHAR     239    // код знака градуса на LCD

// ================= LED LIMITS =================

#define NORM_CO2      800   // нормальный CO2 (ppm)
#define MAX_CO2       1200  // высокий CO2
#define BLINK_LED_CO2 1500  // при превышении мигает

#define MIN_TEMP       21  // температура ниже этого - синий
#define NORM_TEMP      26  // температура выше этого - желтый
#define MAX_TEMP       28  // температура выше этого - красный
#define BLINK_LED_TEMP 35  // температура для мигания

#define MAX_HUM       90  // влажность выше этого - синий
#define NORM_HUM      30  // влажность ниже этого - желтый
#define MIN_HUM       20  // влажность ниже этого - красный
#define BLINK_LED_HUM 15  // влажность для мигания

#define RAIN_FORECAST_SETTLED_MAX 20  // до - хорошо и стабильно (выше - переменно/ухудшение)
#define RAIN_FORECAST_RAIN_MIN    75  // от - осадки очень вероятны

// ================= GRAPH LIMITS =================

#define TEMP_MIN  15    // минимальное значение шкалы температуры (°C)
#define TEMP_MAX  35    // максимальное значение шкалы температуры (°C)
#define HUM_MIN   0     // минимальное значение шкалы влажности (%)
#define HUM_MAX   100   // максимальное значение шкалы влажности (%)
#define PRESS_MIN 720   // минимальное значение шкалы давления (мм рт.ст. или используемая единица)
#define PRESS_MAX 760   // максимальное значение шкалы давления
#define CO2_MIN   400   // минимальное значение шкалы CO2 (ppm)
#define CO2_MAX   2000  // максимальное значение шкалы CO2 (ppm)

// ================= PLOT LOGIC =================

#define DEFAULT_MAX_ONDATA 4095  // если EEPROM пуст, все графики масштабируются автоматически
#define DEFAULT_VIS_ONDATA 4095  // если EEPROM пуст, все графики отображаются

#define PLOT_SAMPLES          15                      // число точек в одном наборе графика (часовой/дневной)
#define PLOT_WIDTH            15                      // ширина графика в символах
#define PLOT_HEIGHT           4                       // высота графика в символах
#define PLOT_HOUR_INTERVAL_MS (4UL * 60UL * 1000UL)   // интервал обновления часового графика (мс)
#define PLOT_DAY_INTERVAL_MS  (96UL * 60UL * 1000UL)  // интервал обновления суточного графика (мс), 96 мин = 1.6 ч
#define PLOT_BAR_FRACT_FACTOR 10                      // множитель фиксированной точки при расчёте заливки столбика
#define PLOT_CELL_ROWS        8                       // пиксельных строк в знакоместе LCD
#define PLOT_BAR_ROW          (PLOT_HEIGHT - 1)       // строка экрана, где лежит основание столбиков графика

// ================= RAIN FORECAST =================
// (прогноз осадков по табличному алгоритму Замбретти, целочисленная арифметика)

#define RAIN_FORECAST_INTERVAL_MS      (30UL * 60UL * 1000UL)             // интервал точек тренда (мс)
#define RAIN_FORECAST_SAMPLE_COUNT     10                                 // число считываний давления для усреднения
#define RAIN_FORECAST_HISTORY_COUNT    6                                  // точек тренда (окно 3 часа при 30 мин)
#define RAIN_FORECAST_LS_EDGE_WEIGHT   5                                  // коэффициент крайних пар для 6 точек
#define RAIN_FORECAST_LS_INNER_WEIGHT  3                                  // коэффициент внутренних пар для 6 точек
#define RAIN_FORECAST_LS_CENTER_WEIGHT 1                                  // коэффициент центральной пары для 6 точек
#define RAIN_FORECAST_LS_PAIR_COUNT    (RAIN_FORECAST_HISTORY_COUNT / 2)  // число пар точек в окне
#define RAIN_FORECAST_LS_DENOMINATOR   35  // знаменатель наклона для 6 равноотстоящих точек
#define RAIN_FORECAST_INTERVALS_PER_H  (3600000UL / RAIN_FORECAST_INTERVAL_MS)  // интервалов тренда в часе
#define RAIN_FORECAST_ZAM_DEADBAND_PA  30                                       // мёртвая зона тренда Замбретти, Па/час
#define RAIN_FORECAST_ZAM_LS_DEADBAND                                                                             \
  (((1UL * RAIN_FORECAST_ZAM_DEADBAND_PA * RAIN_FORECAST_LS_DENOMINATOR) + (RAIN_FORECAST_INTERVALS_PER_H - 1)) / \
   RAIN_FORECAST_INTERVALS_PER_H)  // мёртвая зона в единицах взвешенного наклона
// приведение к уровню моря: P0 = P + P / DIVISOR, где DIVISOR = 8432 / ALTITUDE_M;
// погрешность аппроксимации < 1 Па на диапазоне 970..1040 гПа
#define RAIN_FORECAST_SEA_LEVEL_FACTOR       8432UL  // числитель приведения к уровню моря
#define RAIN_FORECAST_ZAM_SUMMER_START_MONTH 4       // начало летнего сезона
#define RAIN_FORECAST_ZAM_SUMMER_END_MONTH   9       // конец летнего сезона
#define RAIN_FORECAST_ZAM_SEASON_SHIFT_P100  320     // сезонная поправка, 3,2 гПа в сотых долях
#define RAIN_FORECAST_ZAM_INDEX_MAX          26      // число букв алфавита Замбретти
#define RAIN_FORECAST_PERCENT_MIN            0       // нижняя граница процента осадков
#define RAIN_FORECAST_PERCENT_MAX            100     // верхняя граница процента осадков
#define RAIN_FORECAST_ZAM_PERCENT_STEP \
  (RAIN_FORECAST_PERCENT_MAX / (RAIN_FORECAST_ZAM_INDEX_MAX - 1))  // 100/25 = 4 % на букву
#define RAIN_FORECAST_ZAM_ROUND_OFFSET (500000L)                   // +0,5 в единицах Z: округление к ближайшему
#define RAIN_FORECAST_ZAM_SCALE        (1000000L)                  // масштаб коэффициентов Z (k * 10^6)
#define RAIN_FORECAST_ZAM_RISE_NUM     1740L                       // коэффициент k при росте давления (x10^6)
#define RAIN_FORECAST_ZAM_RISE_P_REF   103140L                     // опорное давление роста, гПа x100
#define RAIN_FORECAST_ZAM_FALL_NUM     1553L                       // коэффициент k при падении давления (x10^6)
#define RAIN_FORECAST_ZAM_FALL_P_REF   102995L                     // опорное давление падения, гПа x100
#define RAIN_FORECAST_ZAM_STEADY_NUM   2314L                       // коэффициент k при стационарном давлении (x10^6)
#define RAIN_FORECAST_ZAM_STEADY_P_REF 103081L                     // опорное давление стационарного состояния, гПа x100

// ================= ALTITUDE =================

#define ALTITUDE_DEFAULT 10    // высота над уровнем моря по умолчанию (Санкт-Петербург), м
#define ALTITUDE_MIN     0     // минимальная настраиваемая высота, м
#define ALTITUDE_MAX     1000  // максимальная настраиваемая высота, м
#define ALTITUDE_STEP    10    // шаг изменения высоты, м

// ================= EEPROM =================

#define EEPROM_MAGIC_ADDR                        0    // адрес ячейки с магическим маркером настроек
#define EEPROM_MAGIC_VALUE                       122  // значение-маркер, подтверждающее сохранённые настройки
#define EEPROM_MAX_ONDATA_ADDR                   2    // адрес младшего байта MAX_ONDATA в EEPROM
#define EEPROM_VIS_ONDATA_ADDR                   4    // адрес младшего байта VIS_ONDATA в EEPROM
#define EEPROM_MAIN_DISPLAY_ADDR                 6    // адрес байта, где хранится MainDisplayMode
#define EEPROM_BIGDIG_ADDR                       7    // адрес байта, где хранится флаг больших цифр (0/1)
#define EEPROM_LED_BRIGHT_ADDR                   8    // прежняя настройка яркости LED
#define EEPROM_LCD_BRIGHT_ADDR                   9    // прежняя настройка яркости LCD
#define EEPROM_LED_TYPE_ADDR                     10   // адрес байта, где хранится режим привязки LED
#define EEPROM_PHOTO_RESIST_THRESHOLD_ADDR       11   // адрес младшего байта порога фоторезистора
#define EEPROM_PHOTO_RESIST_THRESHOLD_MAGIC_ADDR 13   // адрес маркера сохранённого порога фоторезистора
#define EEPROM_LED_DAY_BRIGHT_ADDR               14   // дневная яркость LED, %
#define EEPROM_LED_NIGHT_BRIGHT_ADDR             15   // ночная яркость LED, %
#define EEPROM_LCD_DAY_BRIGHT_ADDR               16   // дневная яркость LCD, %
#define EEPROM_LCD_NIGHT_BRIGHT_ADDR             17   // ночная яркость LCD, %
#define EEPROM_BRIGHT_MODES_MAGIC_ADDR           18   // маркер раздельных настроек яркости
#define EEPROM_TEMP_OFFSET_ADDR                  19   // поправка температуры со смещением на -TEMP_OFFSET_MIN
#define EEPROM_TEMP_OFFSET_MAGIC_ADDR            20   // маркер сохранённой поправки температуры
#define EEPROM_ALTITUDE_ADDR                     21   // высота над уровнем моря, м / ALTITUDE_STEP
#define EEPROM_ALTITUDE_MAGIC_ADDR               22   // маркер сохранённой высоты

// ================= MENU =================

#define TIME_SET_TIMEOUT_MS     15000UL  // выход без сохранения при бездействии
#define MENU_IDLE_TIMEOUT_MS    15000UL  // выход из меню настроек при бездействии
#define TIME_SET_YEAR_MIN       2000     // первый доступный год
#define TIME_SET_YEAR_MAX       2099     // последний доступный год
#define TIME_SET_HOURS_COLUMN   7        // колонка поля часов в редакторе времени
#define TIME_SET_MINUTES_COLUMN 10       // колонка поля минут в редакторе времени
#define TIME_SET_DAY_COLUMN     6        // колонка поля дня в редакторе даты
#define TIME_SET_MONTH_COLUMN   9        // колонка поля месяца в редакторе даты
#define TIME_SET_YEAR_COLUMN    12       // колонка поля года в редакторе даты
