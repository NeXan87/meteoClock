#include "display/display.h"

#include <Wire.h>

#include "config.h"
#include "display/custom-chars.h"
#include "drivers/bme280.h"  // для получения данных
#include "drivers/lcd.h"
#include "drivers/mhz19.h"
#include "drivers/rtc.h"         // для времени
#include "led/led-controller.h"  // для автояркости подсветки
#include "logic/clock_display/clock_display.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "ui/clock_settings/clock_settings.h"
#include "ui/enums.h"
#include "ui/ui.h"

using UI::MainDisplayMode;

namespace Display {

// символы, ранее были глобальными в main .ino
static uint8_t rowS[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b10001, 0b01010, 0b00100, 0b00000};
static uint8_t row7[8] = {0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t row6[8] = {0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t row5[8] = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t row4[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t row3[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static uint8_t row2[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static uint8_t row1[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111};

// другие наборы символов (буквы, цифры)
// ... (для краткости не всё включено здесь) можно добавить по необходимости

// текущее состояние дисплея для сравнения
struct DisplayState {
    float temp = -999.0f;
    uint8_t humidity = 255;
    int pres = -1;
    int co2 = -1;
    int rain = -1;
    uint8_t mode0scr = 255;
    bool isBigDigits = false;
    bool initialized = false;
};

static DisplayState prevState;  // состояние для сравнения в крупном режиме

// массивы, используемые для построения больших цифр (переписаны из оригинального скетча)
static uint8_t UB[8] = {0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};   // для двустрочных 7,0 и четырехстрочных 2,3,4,5,6,8,9
static uint8_t UMB[8] = {0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};  // для двустрочных 2,3,5,6,8,9
static uint8_t LMB[8] = {0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};  // для двустрочных 2,3,5,6,8,9
static uint8_t LM2[8] = {0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};  // для двустрочной 4
static uint8_t UT[8] = {0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000};   // для четырехстрочных 2,3,4,5,6,7,8,9,0

static uint8_t KU[8] = {0b00000, 0b00000, 0b00000, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000};  // для верхней части %
static uint8_t KD[8] = {0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b00000, 0b00000, 0b00000};  // для нижней части %
// конец дополнительной графики

// Текущее значение яркости LCD (0..10, 11 - авто)
static uint8_t LCD_BRIGHT = 11;

// Автоматическая/ручная настройка яркости подсветки
static void applyBrightness() {
  int brightness = LCD_BRIGHT_MIN;
  if (LCD_BRIGHT == 11) {
    brightness = LEDController::isDark() ? LCD_BRIGHT_MIN : LCD_BRIGHT_MAX;
  } else {
    brightness = static_cast<int>(LCD_BRIGHT * LCD_BRIGHT * 2.5);
  }

  static int previousBrightness = 0;
  static bool hasAppliedBrightness = false;
  if (!hasAppliedBrightness || brightness != previousBrightness) {
    analogWrite(BACKLIGHT, brightness);
    previousBrightness = brightness;
    hasAppliedBrightness = true;
  }
}

void tick() {
  applyBrightness();
}

void resetState() {
    prevState = DisplayState();  // сброс состояния для крупного режима
    ClockDisplay::resetState();
}

void createCustomChars() {
    // создать символы, которые используются в любом месте
    LCD::createChar(1, rowS);
    LCD::createChar(2, row7);
    LCD::createChar(3, row6);
    LCD::createChar(4, row5);
    LCD::createChar(5, row4);
    LCD::createChar(6, row3);
    LCD::createChar(7, row2);
    LCD::createChar(0, row1);
    // дополнительные символы для русских букв и индикаторов можно определить при необходимости
    prevState.initialized = false;  // сброс состояния при пересоздании символов
}

void loadPlotChars() {
  LCD::createChar(0, rowS);
  LCD::createChar(1, row1);
  LCD::createChar(2, row2);
  LCD::createChar(3, row3);
  LCD::createChar(4, row4);
  LCD::createChar(5, row5);
  LCD::createChar(6, row6);
  LCD::createChar(7, row7);
}

void clear() {
    LCD::clear();
    prevState = DisplayState();  // сброс состояния
    ClockDisplay::resetState();
}

// главная функция, выводящая все показания на экран
// предварительные объявления вспомогательных функций, используемых ниже
static void drawTemp(float dispTemp, int x, int y);
static void drawHum(int dispHum, int x, int y);
static void drawPPM(int dispCO2, int x, int y);
static void drawPres(int dispPres, int x, int y);
static void loadClock();
void drawSensors() {
    // каждый раз обновляем кастомные символы для часов/цифр
    loadClock();

    float dispTemp = BME280::getTemp() + TEMP_OFFSET;
    uint8_t dispHum = BME280::getHumidity();
    int dispPres = BME280::getPres();
#if (CO2_SENSOR == 1)
    int dispCO2 = MHZ19::getCO2();
#else
    int dispCO2 = 0;
#endif
    int dispRain = RainForecast::getRainForecast();

    int hrs = RTC::getHours();
    int mins = RTC::getMinutes();

    MainDisplayMode mode0scr = ClockSettings::getMainDisplayMode();
    bool isBig = ClockSettings::isBigDigitsEnabled();

    // проверка на первую инициализацию или смену режима
    bool forceRedraw = !prevState.initialized ||
                       prevState.mode0scr != static_cast<uint8_t>(mode0scr) ||
                       prevState.isBigDigits != isBig;

    // при смене режима сбрасываем prevState для корректного сравнения
    if (forceRedraw) {
        prevState = DisplayState();
        ClockDisplay::resetState();
    }

    // вывод для LCD2004
    if (forceRedraw || dispTemp != prevState.temp) {
        if (mode0scr != MainDisplayMode::Temperature) {  // температура
            LCD::setCursor(0, 2);
            if (isBig) {
                if (mode0scr == MainDisplayMode::CO2) LCD::setCursor(LCD_PLOT_COLUMN, 2);
                if (mode0scr != MainDisplayMode::CO2) LCD::setCursor(LCD_PLOT_COLUMN, 0);
            }
            int roundedTemp = static_cast<int>(dispTemp >= 0.0F ? dispTemp + 0.5F : dispTemp - 0.5F);
            LCD::printf("%4u%", roundedTemp);
            LCD::write(239);
        } else {
            drawTemp(dispTemp, 0, 0);
        }

        prevState.temp = dispTemp;
    }

    if (forceRedraw || dispHum != prevState.humidity) {
        if (mode0scr != MainDisplayMode::Humidity) {  // влажность
            LCD::setCursor(5, 2);
            if (isBig) LCD::setCursor(LCD_PLOT_COLUMN, 1);
            if (isBig) LCD::printf("%4u%%", dispHum);
            else LCD::printf(" %u%% ", dispHum);
            prevState.humidity = dispHum;
        } else {
            drawHum(dispHum, 0, 0);
        }

        prevState.humidity = dispHum;
    }

#if (CO2_SENSOR == 1)
    if (forceRedraw || dispCO2 != prevState.co2) {
        if (mode0scr != MainDisplayMode::CO2) {  // СО2
            if (isBig) {
                LCD::setCursor(LCD_PLOT_COLUMN, 2);
                LCD::printf("%4dp", dispCO2);
            } else {
                LCD::setCursor(11, 2);
                LCD::printf("%dppm ", dispCO2);
            }
        } else {
            drawPPM(dispCO2, 0, 0);
        }

        prevState.co2 = dispCO2;
    }
#endif

    if (forceRedraw || dispPres != prevState.pres) {
        if (mode0scr != MainDisplayMode::Pressure) {  // давление
            LCD::setCursor(0, 3);
            if (isBig && mode0scr == MainDisplayMode::Time) LCD::setCursor(LCD_PLOT_COLUMN, 3);
            if (isBig && (mode0scr == MainDisplayMode::CO2 || mode0scr == MainDisplayMode::Temperature)) LCD::setCursor(LCD_PLOT_COLUMN, 0);
            if (isBig && mode0scr == MainDisplayMode::Humidity) LCD::setCursor(LCD_PLOT_COLUMN, 1);
            if (isBig) LCD::printf("%4dm", dispPres);
            else if (!(isBig && mode0scr == MainDisplayMode::CO2)) LCD::printf("%dmm", dispPres);
        } else {
            drawPres(dispPres, 0, 0);
        }

        prevState.pres = dispPres;
    }

    if (forceRedraw || dispRain != prevState.rain) {
        if (!isBig) {
            LCD::setCursor(5, 3);
            LCD::print(" rain     ");
            LCD::setCursor(11, 3);
            if (dispRain < 0) LCD::setCursor(10, 3);
            LCD::printf("%d%%", dispRain);
        }

        prevState.rain = dispRain;
    }

    ClockDisplay::drawClock(hrs, mins, mode0scr, isBig, RTC::isDotOn());

    prevState.mode0scr = static_cast<uint8_t>(mode0scr);
    prevState.isBigDigits = isBig;
    prevState.initialized = true;
}

// вспомогательные функции, перенесённые из оригинального скетча
// котируются static, потому что используются только внутри Display.cpp

static void digSeg(int x, int y, int z1, int z2, int z3, int z4, int z5, int z6) {
    LCD::setCursor(static_cast<uint8_t>(x), static_cast<uint8_t>(y));
    LCD::write(static_cast<uint8_t>(z1));
    LCD::write(static_cast<uint8_t>(z2));
    LCD::write(static_cast<uint8_t>(z3));
    if (x <= 11) LCD::print(" ");
    LCD::setCursor(static_cast<uint8_t>(x), static_cast<uint8_t>(y + 1));
    LCD::write(static_cast<uint8_t>(z4));
    LCD::write(static_cast<uint8_t>(z5));
    LCD::write(static_cast<uint8_t>(z6));
    if (x <= 11) LCD::print(" ");
}

static void drawDig(int dig, int x, int y) {
    bool isBig = ClockSettings::isBigDigitsEnabled();
    if (isBig) {
        switch (dig) {
            case 0:
                digSeg(x, y, 255, 0, 255, 255, 32, 255);
                digSeg(x, y + 2, 255, 32, 255, 255, 3, 255);
                break;
            case 1:
                digSeg(x, y, 32, 255, 32, 32, 255, 32);
                digSeg(x, y + 2, 32, 255, 32, 32, 255, 32);
                break;
            case 2:
                digSeg(x, y, 0, 0, 255, 1, 1, 255);
                digSeg(x, y + 2, 255, 2, 2, 255, 3, 3);
                break;
            case 3:
                digSeg(x, y, 0, 0, 255, 1, 1, 255);
                digSeg(x, y + 2, 2, 2, 255, 3, 3, 255);
                break;
            case 4:
                digSeg(x, y, 255, 32, 255, 255, 1, 255);
                digSeg(x, y + 2, 2, 2, 255, 32, 32, 255);
                break;
            case 5:
                digSeg(x, y, 255, 0, 0, 255, 1, 1);
                digSeg(x, y + 2, 2, 2, 255, 3, 3, 255);
                break;
            case 6:
                digSeg(x, y, 255, 0, 0, 255, 1, 1);
                digSeg(x, y + 2, 255, 2, 255, 255, 3, 255);
                break;
            case 7:
                digSeg(x, y, 0, 0, 255, 32, 32, 255);
                digSeg(x, y + 2, 32, 255, 32, 32, 255, 32);
                break;
            case 8:
                digSeg(x, y, 255, 0, 255, 255, 1, 255);
                digSeg(x, y + 2, 255, 2, 255, 255, 3, 255);
                break;
            case 9:
                digSeg(x, y, 255, 0, 255, 255, 1, 255);
                digSeg(x, y + 2, 2, 2, 255, 3, 3, 255);
                break;
            case 10:  // blank
                digSeg(x, y, 32, 32, 32, 32, 32, 32);
                digSeg(x, y + 2, 32, 32, 32, 32, 32, 32);
                break;
        }
    } else {
        // двухстрочные цифры (как в оригинальном скетче)
        switch (dig) {
            case 0:
                digSeg(x, y, 255, 1, 255, 255, 2, 255);
                break;
            case 1:
                digSeg(x, y, 32, 255, 32, 32, 255, 32);
                break;
            case 2:
                digSeg(x, y, 3, 3, 255, 255, 4, 4);
                break;
            case 3:
                digSeg(x, y, 3, 3, 255, 4, 4, 255);
                break;
            case 4:
                digSeg(x, y, 255, 0, 255, 5, 5, 255);
                break;
            case 5:
                digSeg(x, y, 255, 3, 3, 4, 4, 255);
                break;
            case 6:
                digSeg(x, y, 255, 3, 3, 255, 4, 255);
                break;
            case 7:
                digSeg(x, y, 1, 1, 255, 32, 255, 32);
                break;
            case 8:
                digSeg(x, y, 255, 3, 255, 255, 4, 255);
                break;
            case 9:
                digSeg(x, y, 255, 3, 255, 4, 4, 255);
                break;
            case 10:
                digSeg(x, y, 32, 32, 32, 32, 32, 32);
                break;
        }
    }
}

void drawDigit(int digit, int x, int y) {
    drawDig(digit, x, y);
}

static void drawTemp(float dispTemp, int x, int y) {
    int tens = static_cast<int>(dispTemp / 10.0f);
    if (tens == 0) drawDig(10, x, y);
    else drawDig(tens, x, y);
    drawDig(static_cast<int>(dispTemp) % 10, x + 4, y);
    drawDig(static_cast<int>(dispTemp * 10.0f) % 10, x + 9, y);

    if (ClockSettings::isBigDigitsEnabled()) {
        LCD::setCursor(static_cast<uint8_t>(x + 7), static_cast<uint8_t>(y + 3));
        LCD::write(1);  // десятичная точка
    } else {
        LCD::setCursor(static_cast<uint8_t>(x + 7), static_cast<uint8_t>(y + 1));
        LCD::write(46);
    }
    LCD::setCursor(static_cast<uint8_t>(x + 13), static_cast<uint8_t>(y));
    LCD::write(239);
}

static void drawHum(int dispHum, int x, int y) {
    if (dispHum / 100 == 0) drawDig(10, x, y);
    else drawDig(dispHum / 100, x, y);
    if ((dispHum % 100) / 10 == 0) drawDig(0, x + 4, y);
    else drawDig(dispHum / 10, x + 4, y);
    drawDig(static_cast<int>(dispHum) % 10, x + 8, y);
    if (ClockSettings::isBigDigitsEnabled()) {
        LCD::setCursor(static_cast<uint8_t>(x + 12), static_cast<uint8_t>(y + 1));
        LCD::write(239);
        LCD::print("\4");
        LCD::setCursor(static_cast<uint8_t>(x + 12), static_cast<uint8_t>(y + 2));
        LCD::print("\5");
        LCD::write(239);
    } else {
        LCD::setCursor(static_cast<uint8_t>(x + 12), static_cast<uint8_t>(y + 1));
        LCD::print("%");
    }
}

static void drawPPM(int dispCO2, int x, int y) {
    if (dispCO2 / 1000 == 0) drawDig(10, x, y);
    else drawDig(dispCO2 / 1000, x, y);
    drawDig((dispCO2 % 1000) / 100, x + 4, y);
    drawDig((dispCO2 % 100) / 10, x + 8, y);
    drawDig(dispCO2 % 10, x + 12, y);
    LCD::setCursor(static_cast<uint8_t>(LCD_PLOT_COLUMN), 0);
    LCD::print("ppm");
}

static void drawPres(int dispPres, int x, int y) {
    drawDig((dispPres % 1000) / 100, x, y);
    drawDig((dispPres % 100) / 10, x + 4, y);
    drawDig(dispPres % 10, x + 8, y);
    LCD::setCursor(static_cast<uint8_t>(x + 11), static_cast<uint8_t>(1 + (ClockSettings::isBigDigitsEnabled()) * 2));
    LCD::print("mm");
}

static void loadClock() {
    bool isBig = ClockSettings::isBigDigitsEnabled();
    if (isBig) {
        LCD::createChar(0, UT);
        LCD::createChar(1, row3);
        LCD::createChar(2, UB);
        LCD::createChar(3, row5);
        LCD::createChar(4, KU);
        LCD::createChar(5, KD);
    } else {
        LCD::createChar(0, row2);
        LCD::createChar(1, UB);
        LCD::createChar(2, row3);
        LCD::createChar(3, UMB);
        LCD::createChar(4, LMB);
        LCD::createChar(5, LM2);
    }
    // буква дня недели (П/Ч/Б)
    // этот фрагмент требует доступа к часам, но мы можем не создавать его,
    // либо делать в UI, оставлю как заглушку
}

}  // namespace Display
