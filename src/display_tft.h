// Функции работы с TFT дисплеем ST7735 128x160
// Цветные экраны для отображения параметров OBD и статистики

#ifndef DISPLAY_TFT_H
#define DISPLAY_TFT_H

#include <TFT_eSPI.h>
#include "config_tft.h"
#include "obd_decoder.h"

extern TFT_eSPI tft;
extern TFT_eSprite canvas;

static_assert(TFT_ROTATION == 0, "TFT screens are designed for portrait rotation 0");
extern byte CurrentDisplayIDX;
extern float LPK, LPH, LPH_INJ;
extern float trip_obd_fuel_consumption, total_obd_fuel_consumption;
extern float trip_obd_avg_fuel_consumption, total_obd_avg_fuel_consumption;
extern float current_run, total_run;
extern float avg_speed, total_avg_speed;
extern unsigned long current_time, total_time;
extern float since_reset_run, since_reset_avg_speed;
extern float since_reset_fuel_consumption, since_reset_avg_fuel_consumption;
extern unsigned long since_reset_time;
extern volatile uint32_t ToyotaPacketCount, ToyotaErrorCount;
extern volatile uint8_t ToyotaID;
extern volatile uint16_t ToyotaFailBit;
extern unsigned long lastObdUpdateMs;
extern volatile float current_consumption_inj;
extern bool LoggingOn;
extern bool sdFault;
extern bool sdMissing;
extern bool wifiReady;

// Инициализация дисплея
void initDisplay() {
  tft.init();
  tft.setRotation(TFT_ROTATION);  // 0 = портрет 128x160
  tft.fillScreen(COLOR_BG);

  // Подсветка должна быть включена до любых сообщений об ошибке.
  #ifdef TFT_BL
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  #endif

  canvas.setColorDepth(16);
  if (!canvas.createSprite(TFT_WIDTH, TFT_HEIGHT)) {
    Serial.printf("TFT sprite allocation failed: free=%lu max=%lu\n",
                  (unsigned long)ESP.getFreeHeap(),
                  (unsigned long)ESP.getMaxAllocHeap());
    tft.fillScreen(COLOR_BG);
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setTextSize(1);
    tft.setCursor(10, 60);
    tft.print("SPRITE FAIL");
    tft.setCursor(10, 72);
    tft.print("free ");
    tft.print((unsigned long)ESP.getFreeHeap());
    tft.setCursor(10, 84);
    tft.print("max ");
    tft.print((unsigned long)ESP.getMaxAllocHeap());
    while (true) {
      delay(1000);
    }
  }
  Serial.printf("TFT sprite OK: free=%lu max=%lu\n",
                (unsigned long)ESP.getFreeHeap(),
                (unsigned long)ESP.getMaxAllocHeap());
  canvas.fillSprite(COLOR_BG);
  
  // Приветственный экран
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(2);
  canvas.setCursor(30, 30);
  canvas.println("Toyota");

  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(2);
  canvas.setCursor(45, 50);
  canvas.println("OBD1");

  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(20, 75);
  canvas.println("Vista SV30 1993");

  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(25, 100);
  canvas.println("Initializing...");

  canvas.pushSprite(0, 0);
  delay(2000);
}

// Вспомогательная функция: рисование рамки
void drawFrame(int x, int y, int w, int h, uint16_t color) {
  canvas.drawRect(x, y, w, h, color);
}

// Вспомогательная функция: вывод параметра
void drawParameter(int x, int y, const char* label, float value, const char* unit, uint16_t color) {
  // Метка
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(x, y);
  canvas.print(label);
  
  // Значение
  canvas.setTextColor(color, COLOR_BG);
  canvas.setTextSize(2);
  canvas.setCursor(x, y + 12);
  canvas.print(value, 1);
  
  // Единицы
  canvas.setTextSize(1);
  canvas.print(" ");
  canvas.print(unit);
}

// Индикатор удержания кнопки для сброса.
void drawHoldProgress(uint8_t percent) {
  static bool frameDrawn = false;
  if (percent > 100) percent = 100;
  if (percent == 0) frameDrawn = false;

  if (!frameDrawn) {
    canvas.fillRect(14, 58, 100, 34, COLOR_BG);
    canvas.drawRect(14, 58, 100, 34, COLOR_WARN);
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    canvas.setTextSize(1);
    canvas.setCursor(22, 64);
    canvas.print("HOLD TO RESET");
    canvas.drawRect(20, 78, 88, 6, COLOR_GRAY);
    frameDrawn = true;
  }

  const int width = (84 * percent) / 100;
  canvas.fillRect(22, 80, 84, 2, COLOR_BG);
  if (width > 0) {
    canvas.fillRect(22, 80, width, 2, COLOR_ERROR);
  }
  canvas.pushSprite(0, 0);
}

// Нижняя строка статуса: SD, точка доступа, ECU и возраст пакета.
void drawStatusBar() {
  canvas.drawLine(0, 147, 128, 147, COLOR_GRAY);
  canvas.setTextSize(1);

#if defined(DEMO_MODE)
  canvas.setTextColor(COLOR_GRAY, COLOR_BG);
  canvas.setCursor(2, 150);
  canvas.print("DEMO");
#else
  if (sdFault) {
    canvas.setTextColor(COLOR_ERROR, COLOR_BG);
    canvas.setCursor(2, 150);
    canvas.print("SD ERR");
  } else if (sdMissing) {
    canvas.setTextColor(COLOR_WARN, COLOR_BG);
    canvas.setCursor(2, 150);
    canvas.print("NO SD");
  } else {
    canvas.setTextColor(LoggingOn ? COLOR_VALUE : COLOR_GRAY, COLOR_BG);
    canvas.setCursor(2, 150);
    canvas.print("SD");
  }
#endif

  canvas.setTextColor(wifiReady ? COLOR_VALUE : COLOR_ERROR, COLOR_BG);
  canvas.setCursor(42, 150);
  canvas.print(wifiReady ? "AP" : "AP!");

  const bool obdLive = lastObdUpdateMs != 0 &&
                       (millis() - lastObdUpdateMs) < 3000;
  canvas.setTextColor(obdLive ? COLOR_VALUE : COLOR_ERROR, COLOR_BG);
  canvas.setCursor(66, 150);
  canvas.print(obdLive ? "ECU" : "ECU!");

  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(96, 150);
  if (lastObdUpdateMs == 0) {
    canvas.print("--");
  } else {
    const unsigned long ageMs = millis() - lastObdUpdateMs;
    if (ageMs < 10000) {
      canvas.print(ageMs / 1000.0, 1);
      canvas.print("s");
    } else {
      unsigned long ageSec = ageMs / 1000;
      if (ageSec > 9999) ageSec = 9999;
      canvas.print(ageSec);
      canvas.print("s");
    }
  }
}

// Прототипы функций экранов (объявления)
void DrawCurrentFuelConsumption();
void DrawTotalFuelConsumption();
void drawTimeDistance();
void drawAllData();
void drawExtraData();
void drawGraphScreen();
void drawPeriod();
void drawDiagnostics();

// Выбор экрана для отображения
void drawScreenSelector() {
  switch (CurrentDisplayIDX) {
    case 1: DrawCurrentFuelConsumption(); break;
    case 2: DrawTotalFuelConsumption(); break;
    case 3: drawTimeDistance(); break;
    case 4: drawAllData(); break;
    case 5: drawExtraData(); break;
    case 6: drawGraphScreen(); break;
    case 7: drawPeriod(); break;
    case 8: drawDiagnostics(); break;
    default: CurrentDisplayIDX = 1;
  }
  drawStatusBar();
  canvas.pushSprite(0, 0);
}

// ЭКРАН 1: Текущий расход топлива (для 128x160 вертикально)
void DrawCurrentFuelConsumption() {
  canvas.fillSprite(COLOR_BG);
  
  // Заголовок
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("CURRENT TRIP");
  
  
  // Разделитель
  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  // Скорость (большая)
  float speed = getOBDdata(OBD_SPD);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(10, 25);
  canvas.print("Speed km/h");
  
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setTextSize(4);
  canvas.setCursor(20, 40);
  canvas.print((int)speed);
  
  // Обороты
  float rpm = getOBDdata(OBD_RPM);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(10, 80);
  canvas.print("RPM");
  
  canvas.setTextColor(COLOR_WARN, COLOR_BG);
  canvas.setTextSize(2);
  canvas.setCursor(10, 92);
  canvas.print((int)rpm);
  
  // Мгновенный расход
  const bool showLpk = (speed > 1 && LPK < 99.9);
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(10, 110);
  if (showLpk) {
    canvas.print("L/100km:");
  } else {
    canvas.print("L/hour:");
  }
  
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setTextSize(2);
  canvas.setCursor(10, 120);
  if (showLpk) {
    canvas.print(LPK, 1);
  } else {
    canvas.print(LPH, 1);
  }
  
  // Средний расход
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(10, 137);
  canvas.print("Avg:");
  
  canvas.setTextColor(COLOR_WARN, COLOR_BG);
  canvas.setCursor(40, 137);
  if (trip_obd_avg_fuel_consumption < 99.9) {
    canvas.print(trip_obd_avg_fuel_consumption, 1);
  } else {
    canvas.print("--");
  }
  canvas.print("L");
}

// ЭКРАН 2: Общий расход топлива
void DrawTotalFuelConsumption() {
  canvas.fillSprite(COLOR_BG);
  
  // Заголовок
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("TOTAL STATS");
  
  
  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  // Общее потребление
  drawParameter(5, 25, "Total fuel:", total_obd_fuel_consumption, "L", COLOR_VALUE);
  
  // Общий пробег
  drawParameter(5, 60, "Distance:", total_run, "km", COLOR_VALUE);
  
  // Средний расход за все время
  drawParameter(5, 95, "Avg cons:", total_obd_avg_fuel_consumption, "L/100", COLOR_WARN);
}

// ЭКРАН 3: Пробег и время
void drawTimeDistance() {
  canvas.fillSprite(COLOR_BG);
  
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("TRIP INFO");
  
  
  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  // Текущий пробег
  drawParameter(5, 25, "Trip dist:", current_run, "km", COLOR_VALUE);
  
  // Общий пробег
  drawParameter(5, 60, "Total dist:", total_run, "km", COLOR_VALUE);
  
  // Средняя скорость
  drawParameter(5, 95, "Avg speed:", total_avg_speed, "km/h", COLOR_WARN);
}

// ЭКРАН 4: Все основные параметры (компактно)
void drawAllData() {
  canvas.fillSprite(COLOR_BG);
  
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("ENGINE DATA");
  
  
  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  int y = 22;
  int spacing = 16;
  
  // Левая колонка
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  
  canvas.setCursor(5, y);
  canvas.print("RPM:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(35, y);
  canvas.print((int)getOBDdata(OBD_RPM));
  
  y += spacing;
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(5, y);
  canvas.print("ECT:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(35, y);
  canvas.print((int)getOBDdata(OBD_ECT));
  canvas.print("C");
  
  y += spacing;
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(5, y);
  canvas.print("TPS:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(35, y);
  canvas.print((int)getOBDdata(OBD_TPS));
  canvas.print("%");
  
  y += spacing;
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(5, y);
  canvas.print("SPD:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(35, y);
  canvas.print((int)getOBDdata(OBD_SPD));
  
  // Правая колонка
  y = 22;
  
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(70, y);
  canvas.print("INJ:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(100, y);
  canvas.print(getOBDdata(OBD_INJ), 1);
  
  y += spacing;
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(70, y);
  canvas.print("IGN:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(100, y);
  canvas.print((int)getOBDdata(OBD_IGN));
  
  y += spacing;
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(70, y);
  canvas.print("IAC:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(100, y);
  canvas.print((int)getOBDdata(OBD_IAC));
  
  y += spacing;
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(70, y);
  canvas.print("MAP:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(100, y);
  canvas.print((int)getOBDdata(OBD_MAP));
  
  // Разделитель
  canvas.drawLine(65, 22, 65, 105, COLOR_GRAY);
}

// ЭКРАН 5: Дополнительные данные и флаги
void drawExtraData() {
  canvas.fillSprite(COLOR_BG);
  
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("SYSTEM FLAGS");
  
  
  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  int y = 25;
  int spacing = 13;
  
  // Функция отображения флага
  auto drawFlag = [&](const char* label, bool active) {
    canvas.setTextColor(COLOR_TEXT, COLOR_BG);
    canvas.setCursor(10, y);
    canvas.print(label);
    
    // Индикатор
    if (active) {
      canvas.fillCircle(120, y + 3, 4, COLOR_VALUE);  // Зеленая точка
    } else {
      canvas.drawCircle(120, y + 3, 4, COLOR_GRAY);   // Серый круг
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
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(10, y + 5);
  canvas.print("O2 Sensor:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(80, y + 5);
  canvas.print(getOBDdata(OBD_OXSENS), 2);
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
  
  canvas.fillSprite(COLOR_BG);
  
  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("RPM GRAPH");
  
  
  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);
  
  // Текущее значение
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setTextSize(2);
  canvas.setCursor(10, 25);
  canvas.print((int)getOBDdata(OBD_RPM));
  canvas.setTextSize(1);
  canvas.print(" RPM");
  
  // График
  int graphX = 10;
  int graphY = 50;
  int graphW = 108;
  int graphH = 70;
  
  canvas.drawRect(graphX, graphY, graphW, graphH, COLOR_GRAY);
  
  // Рисуем линии графика
  for (int i = 1; i < GRAPH_POINTS; i++) {
    int x1 = graphX + ((i - 1) * graphW / GRAPH_POINTS);
    int y1 = graphY + graphH - (int)(graphData[(graphIndex + i - 1) % GRAPH_POINTS] * graphH / 80);
    int x2 = graphX + (i * graphW / GRAPH_POINTS);
    int y2 = graphY + graphH - (int)(graphData[(graphIndex + i) % GRAPH_POINTS] * graphH / 80);
    
    // Ограничиваем координаты
    y1 = constrain(y1, graphY, graphY + graphH);
    y2 = constrain(y2, graphY, graphY + graphH);
    
    canvas.drawLine(x1, y1, x2, y2, COLOR_VALUE);
  }
}

// Компактная строка для экрана периода.
void drawPeriodRow(int y, const char *label, float value, uint8_t digits,
                   const char *unit) {
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, y);
  canvas.print(label);

  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(68, y);
  canvas.print(value, digits);
  canvas.print(" ");
  canvas.print(unit);
}

// ЭКРАН 7: статистика с последнего сброса
void drawPeriod() {
  canvas.fillSprite(COLOR_BG);

  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("SINCE RESET");

  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);

  drawPeriodRow(24, "Distance", since_reset_run, 1, "km");
  drawPeriodRow(44, "Time", since_reset_time / 3600000.0, 1, "h");
  drawPeriodRow(64, "Avg speed", since_reset_avg_speed, 1, "km/h");
  drawPeriodRow(84, "Fuel", since_reset_fuel_consumption, 2, "L");
  drawPeriodRow(104, "Avg cons", since_reset_avg_fuel_consumption, 0, "L/100");
}

// ЭКРАН 8: диагностика OBD
void drawDiagRow(int y, const char *label, unsigned long value) {
  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, y);
  canvas.print(label);

  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(68, y);
  canvas.print(value);
}

void drawDiagnostics() {
  canvas.fillSprite(COLOR_BG);

  canvas.setTextColor(COLOR_TITLE, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 5);
  canvas.print("OBD STATUS");

  canvas.drawLine(0, 18, 128, 18, COLOR_GRAY);

  drawDiagRow(24, "Packets:", (unsigned long)ToyotaPacketCount);
  drawDiagRow(42, "Errors:", (unsigned long)ToyotaErrorCount);

  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 60);
  canvas.print("Last ID:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(68, 60);
  if (ToyotaPacketCount == 0) {
    canvas.print("n/a");
  } else {
    canvas.print("0x");
    canvas.print((unsigned int)ToyotaID, HEX);
  }

  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setTextSize(1);
  canvas.setCursor(5, 78);
  canvas.print("Age, ms:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(68, 78);
  if (lastObdUpdateMs == 0) {
    canvas.print("n/a");
  } else {
    canvas.print((unsigned long)(millis() - lastObdUpdateMs));
  }

  canvas.setTextColor(COLOR_TEXT, COLOR_BG);
  canvas.setCursor(5, 96);
  canvas.print("Fail bit:");
  canvas.setTextColor(COLOR_VALUE, COLOR_BG);
  canvas.setCursor(68, 96);
  if (ToyotaPacketCount == 0 && ToyotaErrorCount == 0) {
    canvas.print("n/a");
  } else if (ToyotaFailBit == 0) {
    canvas.print("OK");
  } else {
    canvas.print((unsigned int)ToyotaFailBit);
  }
}

#endif // DISPLAY_TFT_H
