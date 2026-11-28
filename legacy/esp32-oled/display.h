// Функции работы с дисплеем
// Экраны для отображения параметров OBD и статистики

#ifndef DISPLAY_H
#define DISPLAY_H

#include <U8g2lib.h>
#include "config.h"

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
extern byte CurrentDisplayIDX;
extern float LPK, LPH, LPH_INJ;
extern float trip_obd_fuel_consumption, total_obd_fuel_consumption;
extern float trip_obd_avg_fuel_consumption, total_obd_avg_fuel_consumption;
extern float current_run, total_run;
extern float avg_speed, total_avg_speed;
extern unsigned long current_time, total_time;
extern float current_consumption_inj;
extern bool LoggingOn;

// Выбор экрана для отображения
void drawScreenSelector() {
  switch (CurrentDisplayIDX) {
    case 1: DrawCurrentFuelConsumption(); break;
    case 2: DrawTotalFuelConsumption(); break;
    case 3: drawTimeDistance(); break;
    case 4: drawAllData(); break;
    case 5: drawExtraData(); break;
    case 6: drawExtraFlags(); break;
    default: CurrentDisplayIDX = 1;
  }
}

// ЭКРАН 1: Текущий расход топлива
void DrawCurrentFuelConsumption() {
  u8g2.clearBuffer();
  
  u8g2.setFont(u8g2_font_profont15_tr);
  u8g2.drawStr(0, 12, "CURRENT");
  u8g2.drawStr(106, 12, "L");
  if (LoggingOn) u8g2.drawStr(119, 12, "#");
  
  u8g2.setCursor(59, 12);
#if defined(INJECTOR_ENABLED)
  u8g2.print(current_consumption_inj, 1);
#else
  u8g2.print(trip_obd_fuel_consumption, 1);
#endif
  
  float speed = getOBDdata(OBD_SPD);
  if (speed > 1) {
    u8g2.setFont(u8g2_font_profont12_tr);
    u8g2.drawStr(0, 32, "L/100Km");
    u8g2.setFont(u8g2_font_profont22_tr);
    u8g2.setCursor(0, 54);
    u8g2.print(LPK, 1);
  } else {
    u8g2.setFont(u8g2_font_profont12_tr);
    u8g2.drawStr(0, 32, "L/Hour");
    u8g2.setFont(u8g2_font_profont22_tr);
    u8g2.setCursor(0, 54);
    u8g2.print(LPH, 1);
  }
  
  u8g2.setFont(u8g2_font_profont12_tr);
  u8g2.drawStr(60, 32, "Average");
  u8g2.setFont(u8g2_font_profont22_tr);
  u8g2.setCursor(60, 54);
  if (trip_obd_avg_fuel_consumption < 100) {
    u8g2.print(trip_obd_avg_fuel_consumption, 1);
  } else {
    u8g2.drawStr(60, 54, "---");
  }
  
  u8g2.sendBuffer();
}

// ЭКРАН 2: Общий расход топлива
void DrawTotalFuelConsumption() {
  u8g2.clearBuffer();
  
  u8g2.setFont(u8g2_font_profont15_tr);
  u8g2.drawStr(0, 12, "TOTAL");
  u8g2.drawStr(90, 12, "L");
  if (LoggingOn) u8g2.drawStr(119, 12, "#");
  
  u8g2.setCursor(44, 12);
  u8g2.print(total_obd_fuel_consumption, 1);
  
  float speed = getOBDdata(OBD_SPD);
  if (speed > 1) {
    u8g2.setFont(u8g2_font_profont12_tr);
    u8g2.drawStr(0, 32, "L/100Km");
    u8g2.setFont(u8g2_font_profont22_tr);
    u8g2.setCursor(0, 54);
    u8g2.print(LPK, 1);
  } else {
    u8g2.setFont(u8g2_font_profont12_tr);
    u8g2.drawStr(0, 32, "L/Hour");
    u8g2.setFont(u8g2_font_profont22_tr);
    u8g2.setCursor(0, 54);
    u8g2.print(LPH, 1);
  }
  
  u8g2.setFont(u8g2_font_profont12_tr);
  u8g2.drawStr(60, 32, "Average");
  u8g2.setFont(u8g2_font_profont22_tr);
  u8g2.setCursor(60, 54);
  if (total_obd_avg_fuel_consumption < 100) {
    u8g2.print(total_obd_avg_fuel_consumption, 1);
  } else {
    u8g2.drawStr(60, 54, "---");
  }
  
  u8g2.sendBuffer();
}

// ЭКРАН 3: Пробег и время
void drawTimeDistance() {
  u8g2.clearBuffer();
  
  u8g2.setFont(u8g2_font_profont15_tr);
  u8g2.drawStr(0, 12, "TOTAL");
  u8g2.drawStr(90, 12, "KM");
  if (LoggingOn) u8g2.drawStr(119, 12, "#");
  
  u8g2.setCursor(44, 12);
  u8g2.print(total_run, 1);
  
  u8g2.setFont(u8g2_font_profont12_tr);
  u8g2.drawStr(0, 32, "Avg SPD");
  u8g2.setFont(u8g2_font_profont22_tr);
  u8g2.setCursor(0, 54);
  u8g2.print(total_avg_speed, 1);
  
  u8g2.setFont(u8g2_font_profont12_tr);
  u8g2.drawStr(60, 32, "Time (M)");
  u8g2.setFont(u8g2_font_profont22_tr);
  u8g2.setCursor(60, 54);
  u8g2.print((float)total_time / 60000.0, 1);
  
  u8g2.sendBuffer();
}

// ЭКРАН 4: Все основные параметры
void drawAllData() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_profont12_tr);
  
  // Левая колонка
  u8g2.drawStr(0, 12, "INJ");
  u8g2.setCursor(25, 12);
  u8g2.print(getOBDdata(OBD_INJ), 1);
  
  u8g2.drawStr(0, 24, "IGN");
  u8g2.setCursor(25, 24);
  u8g2.print((int)getOBDdata(OBD_IGN));
  
  u8g2.drawStr(0, 36, "IAC");
  u8g2.setCursor(25, 36);
  u8g2.print((int)getOBDdata(OBD_IAC));
  
  u8g2.drawStr(0, 48, "RPM");
  u8g2.setCursor(25, 48);
  u8g2.print((int)getOBDdata(OBD_RPM));
  
  // Разделитель
  u8g2.drawVLine(63, 0, 64);
  
  // Правая колонка
  u8g2.drawStr(65, 12, "MAP");
  u8g2.setCursor(92, 12);
  u8g2.print((int)getOBDdata(OBD_MAP));
  
  u8g2.drawStr(65, 24, "ECT");
  u8g2.setCursor(92, 24);
  u8g2.print((int)getOBDdata(OBD_ECT));
  
  u8g2.drawStr(65, 36, "TPS");
  u8g2.setCursor(92, 36);
  u8g2.print((int)getOBDdata(OBD_TPS));
  
  u8g2.drawStr(65, 48, "SPD");
  u8g2.setCursor(92, 48);
  u8g2.print((int)getOBDdata(OBD_SPD));
  
  u8g2.sendBuffer();
}

// ЭКРАН 5: Дополнительные данные
void drawExtraData() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_profont12_tr);
  
  // Левая колонка
  u8g2.drawStr(0, 12, "O2s");
  u8g2.setCursor(25, 12);
  u8g2.print((int)getOBDdata(OBD_OXSENS));
  
  u8g2.drawStr(0, 36, "SEN");
  u8g2.setCursor(25, 36);
  u8g2.print((int)getOBDdata(OBD_FLAG_ASE));
  
  u8g2.drawStr(0, 48, "CLD");
  u8g2.setCursor(25, 48);
  u8g2.print((int)getOBDdata(OBD_FLAG_COLD));
  
  // Разделитель
  u8g2.drawVLine(63, 0, 64);
  
  // Правая колонка
  u8g2.drawStr(65, 12, "DET");
  u8g2.setCursor(92, 12);
  u8g2.print((int)getOBDdata(OBD_FLAG_KNOCK));
  
  u8g2.drawStr(65, 24, "FE1");
  u8g2.setCursor(92, 24);
  u8g2.print((int)getOBDdata(OBD_FLAG_O2_LOOP));
  
  u8g2.drawStr(65, 36, "FE2");
  u8g2.setCursor(92, 36);
  u8g2.print((int)getOBDdata(OBD_FLAG_ENRICH));
  
  u8g2.drawStr(65, 48, "STR");
  u8g2.setCursor(92, 48);
  u8g2.print((int)getOBDdata(OBD_FLAG_STARTER));
  
  u8g2.sendBuffer();
}

// ЭКРАН 6: Флаги состояния
void drawExtraFlags() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_profont12_tr);
  
  // Левая колонка
  u8g2.drawStr(0, 12, "IDL");
  u8g2.setCursor(25, 12);
  u8g2.print((int)getOBDdata(OBD_FLAG_IDLE));
  
  u8g2.drawStr(0, 24, "CND");
  u8g2.setCursor(25, 24);
  u8g2.print((int)getOBDdata(OBD_FLAG_AC));
  
  u8g2.drawStr(0, 36, "NEU");
  u8g2.setCursor(25, 36);
  u8g2.print((int)getOBDdata(OBD_FLAG_NEUTRAL));
  
  u8g2.drawStr(0, 48, "EN1");
  u8g2.setCursor(25, 48);
  u8g2.print((int)getOBDdata(OBD_FLAG_MIXTURE1));
  
  // Разделитель
  u8g2.drawVLine(63, 0, 64);
  
  // Правая колонка
  u8g2.drawStr(65, 12, "EN2");
  u8g2.setCursor(92, 12);
  u8g2.print((int)getOBDdata(OBD_FLAG_MIXTURE2));
  
  u8g2.sendBuffer();
}

#endif // DISPLAY_H
