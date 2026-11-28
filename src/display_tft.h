// Функции работы с TFT дисплеем ST7735 128x160
// Цветные экраны для отображения параметров OBD и статистики

#ifndef DISPLAY_TFT_H
#define DISPLAY_TFT_H

#include <TFT_eSPI.h>
#include "config_tft.h"
#include "obd_decoder.h"

extern TFT_eSPI tft;
extern byte CurrentDisplayIDX;
extern float LPK, LPH, LPH_INJ;
extern float trip_obd_fuel_consumption, total_obd_fuel_consumption;
extern float trip_obd_avg_fuel_consumption, total_obd_avg_fuel_consumption;
extern float current_run, total_run;
extern float avg_speed, total_avg_speed;
extern unsigned long current_time, total_time;
extern float current_consumption_inj;
extern bool LoggingOn;

// Инициализация дисплея
void initDisplay() {
  tft.init();
  tft.setRotation(TFT_ROTATION);  // 1 = горизонтально (160x128)
  tft.fillScreen(COLOR_BG);
  
  // Настройка подсветки (если используется)
  #ifdef TFT_BL
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);  // Включить подсветку
  #endif
  
  // Приветственный экран
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(30, 30);
  tft.println("Toyota");

  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(45, 50);
  tft.println("OBD1");
  
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(20, 75);
  tft.println("Vista SV30 1993");
  
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(25, 100);
  tft.println("Initializing...");
  
  delay(2000);
}

// Вспомогательная функция: рисование рамки
void drawFrame(int x, int y, int w, int h, uint16_t color) {
  tft.drawRect(x, y, w, h, color);
}

// Вспомогательная функция: вывод параметра
void drawParameter(int x, int y, const char* label, float value, const char* unit, uint16_t color) {
  // Метка
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(x, y);
  tft.print(label);
  
  // Значение
  tft.setTextColor(color, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(x, y + 12);
  tft.print(value, 1);
  
  // Единицы
  tft.setTextSize(1);
  tft.print(" ");
  tft.print(unit);
}

// Прототипы функций экранов (объявления)
void DrawCurrentFuelConsumption();
void DrawTotalFuelConsumption();
void drawTimeDistance();
void drawAllData();
void drawExtraData();
void drawGraphScreen();

// Выбор экрана для отображения
void drawScreenSelector() {
  switch (CurrentDisplayIDX) {
    case 1: DrawCurrentFuelConsumption(); break;
    case 2: DrawTotalFuelConsumption(); break;
    case 3: drawTimeDistance(); break;
    case 4: drawAllData(); break;
    case 5: drawExtraData(); break;
    case 6: drawGraphScreen(); break;
    default: CurrentDisplayIDX = 1;
  }
}

// ЭКРАН 1: Текущий расход топлива (для 128x160 вертикально)
void DrawCurrentFuelConsumption() {
  tft.fillScreen(COLOR_BG);
  
  // Заголовок
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(5, 5);
  tft.print("CURRENT TRIP");
  
  if (LoggingOn) {
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setCursor(100, 5);
    tft.print("REC");
  }
  
  // Разделитель
  tft.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  // Скорость (большая)
  float speed = getOBDdata(OBD_SPD);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(10, 25);
  tft.print("Speed km/h");
  
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setTextSize(4);
  tft.setCursor(20, 40);
  tft.print((int)speed);
  
  // Обороты
  float rpm = getOBDdata(OBD_RPM);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(10, 80);
  tft.print("RPM");
  
  tft.setTextColor(COLOR_WARN, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(10, 92);
  tft.print((int)rpm);
  
  // Мгновенный расход
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(10, 115);
  if (speed > 1) {
    tft.print("L/100km:");
  } else {
    tft.print("L/hour:");
  }
  
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(10, 127);
  if (speed > 1 && LPK < 99.9) {
    tft.print(LPK, 1);
  } else {
    tft.print(LPH, 1);
  }
  
  // Средний расход
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(10, 145);
  tft.print("Avg:");
  
  tft.setTextColor(COLOR_WARN, COLOR_BG);
  tft.setCursor(40, 145);
  if (trip_obd_avg_fuel_consumption < 99.9) {
    tft.print(trip_obd_avg_fuel_consumption, 1);
  } else {
    tft.print("--");
  }
  tft.print("L");
}

// ЭКРАН 2: Общий расход топлива
void DrawTotalFuelConsumption() {
  tft.fillScreen(COLOR_BG);
  
  // Заголовок
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(5, 5);
  tft.print("TOTAL STATS");
  
  if (LoggingOn) {
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setCursor(140, 5);
    tft.print("REC");
  }
  
  tft.drawLine(0, 18, 160, 18, COLOR_GRAY);
  
  // Общее потребление
  drawParameter(5, 25, "Total fuel:", total_obd_fuel_consumption, "L", COLOR_VALUE);
  
  // Общий пробег
  drawParameter(5, 60, "Distance:", total_run, "km", COLOR_VALUE);
  
  // Средний расход за все время
  drawParameter(5, 95, "Avg cons:", total_obd_avg_fuel_consumption, "L/100", COLOR_WARN);
}

// ЭКРАН 3: Пробег и время
void drawTimeDistance() {
  tft.fillScreen(COLOR_BG);
  
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(5, 5);
  tft.print("TRIP INFO");
  
  if (LoggingOn) {
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setCursor(140, 5);
    tft.print("REC");
  }
  
  tft.drawLine(0, 18, 160, 18, COLOR_GRAY);
  
  // Текущий пробег
  drawParameter(5, 25, "Trip dist:", current_run, "km", COLOR_VALUE);
  
  // Общий пробег
  drawParameter(5, 60, "Total dist:", total_run, "km", COLOR_VALUE);
  
  // Средняя скорость
  drawParameter(5, 95, "Avg speed:", total_avg_speed, "km/h", COLOR_WARN);
}

// ЭКРАН 4: Все основные параметры (компактно)
void drawAllData() {
  tft.fillScreen(COLOR_BG);
  
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(5, 5);
  tft.print("ENGINE DATA");
  
  if (LoggingOn) {
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setCursor(140, 5);
    tft.print("REC");
  }
  
  tft.drawLine(0, 18, 160, 18, COLOR_GRAY);
  
  int y = 22;
  int spacing = 16;
  
  // Левая колонка
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  
  tft.setCursor(5, y);
  tft.print("RPM:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(35, y);
  tft.print((int)getOBDdata(OBD_RPM));
  
  y += spacing;
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(5, y);
  tft.print("ECT:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(35, y);
  tft.print((int)getOBDdata(OBD_ECT));
  tft.print("C");
  
  y += spacing;
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(5, y);
  tft.print("TPS:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(35, y);
  tft.print((int)getOBDdata(OBD_TPS));
  tft.print("%");
  
  y += spacing;
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(5, y);
  tft.print("SPD:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(35, y);
  tft.print((int)getOBDdata(OBD_SPD));
  
  // Правая колонка
  y = 22;
  
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(70, y);
  tft.print("INJ:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(100, y);
  tft.print(getOBDdata(OBD_INJ), 1);
  
  y += spacing;
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(70, y);
  tft.print("IGN:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(100, y);
  tft.print((int)getOBDdata(OBD_IGN));
  
  y += spacing;
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(70, y);
  tft.print("IAC:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(100, y);
  tft.print((int)getOBDdata(OBD_IAC));
  
  y += spacing;
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(70, y);
  tft.print("MAP:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(100, y);
  tft.print((int)getOBDdata(OBD_MAP));
  
  // Разделитель
  tft.drawLine(65, 22, 65, 105, COLOR_GRAY);
}

// ЭКРАН 5: Дополнительные данные и флаги
void drawExtraData() {
  tft.fillScreen(COLOR_BG);
  
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(5, 5);
  tft.print("SYSTEM FLAGS");
  
  if (LoggingOn) {
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setCursor(140, 5);
    tft.print("REC");
  }
  
  tft.drawLine(0, 18, 160, 18, COLOR_GRAY);
  
  int y = 25;
  int spacing = 13;
  
  // Функция отображения флага
  auto drawFlag = [&](const char* label, bool active) {
    tft.setTextColor(COLOR_TEXT, COLOR_BG);
    tft.setCursor(10, y);
    tft.print(label);
    
    // Индикатор
    if (active) {
      tft.fillCircle(150, y + 3, 4, COLOR_VALUE);  // Зеленая точка
    } else {
      tft.drawCircle(150, y + 3, 4, COLOR_GRAY);   // Серый круг
    }
    
    y += spacing;
  };
  
  // Отображаем флаги
  drawFlag("Cold engine", getOBDdata(OBD_FLAG_COLD));
  drawFlag("Knock detect", getOBDdata(OBD_FLAG_KNOCK));
  drawFlag("O2 feedback", getOBDdata(OBD_FLAG_O2_LOOP));
  drawFlag("Idle mode", getOBDdata(OBD_FLAG_IDLE));
  drawFlag("A/C active", getOBDdata(OBD_FLAG_AC));
  drawFlag("Neutral", getOBDdata(OBD_FLAG_NEUTRAL));
  
  // Лямбда-зонд
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setCursor(10, y + 5);
  tft.print("O2 Sensor:");
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setCursor(80, y + 5);
  tft.print(getOBDdata(OBD_OXSENS), 2);
}

// ЭКРАН 6: График параметра (упрощенный)
#define GRAPH_POINTS 80
float graphData[GRAPH_POINTS];
int graphIndex = 0;

void drawGraphScreen() {
  static unsigned long lastUpdate = 0;
  
  // Обновляем данные каждые 200мс
  if (millis() - lastUpdate > 200) {
    graphData[graphIndex] = getOBDdata(OBD_RPM) / 100.0; // Масштаб для графика
    graphIndex = (graphIndex + 1) % GRAPH_POINTS;
    lastUpdate = millis();
  }
  
  tft.fillScreen(COLOR_BG);
  
  tft.setTextColor(COLOR_TITLE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(5, 5);
  tft.print("RPM GRAPH");
  
  if (LoggingOn) {
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setCursor(140, 5);
    tft.print("REC");
  }
  
  tft.drawLine(0, 18, 160, 18, COLOR_GRAY);
  
  // Текущее значение
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(10, 25);
  tft.print((int)getOBDdata(OBD_RPM));
  tft.setTextSize(1);
  tft.print(" RPM");
  
  // График
  int graphX = 10;
  int graphY = 50;
  int graphW = 108;
  int graphH = 70;
  
  tft.drawRect(graphX, graphY, graphW, graphH, COLOR_GRAY);
  
  // Рисуем линии графика
  for (int i = 1; i < GRAPH_POINTS; i++) {
    int x1 = graphX + ((i - 1) * graphW / GRAPH_POINTS);
    int y1 = graphY + graphH - (int)(graphData[(graphIndex + i - 1) % GRAPH_POINTS] * graphH / 80);
    int x2 = graphX + (i * graphW / GRAPH_POINTS);
    int y2 = graphY + graphH - (int)(graphData[(graphIndex + i) % GRAPH_POINTS] * graphH / 80);
    
    // Ограничиваем координаты
    y1 = constrain(y1, graphY, graphY + graphH);
    y2 = constrain(y2, graphY, graphY + graphH);
    
    tft.drawLine(x1, y1, x2, y2, COLOR_VALUE);
  }
}

#endif // DISPLAY_TFT_H
