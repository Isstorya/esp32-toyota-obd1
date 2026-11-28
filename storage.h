// Функции работы с Preferences (замена EEPROM)
// Сохранение статистики в энергонезависимую память ESP32

#ifndef STORAGE_H
#define STORAGE_H

#include <Preferences.h>
#include "config.h"

extern Preferences preferences;
extern float total_run;
extern unsigned long total_time;
extern float total_obd_inj_dur;
extern float trip_obd_inj_dur;
extern float total_obd_fuel_consumption;
extern float current_run;
extern unsigned long current_time;
extern float trip_obd_fuel_consumption;

#if defined(INJECTOR_ENABLED)
extern float total_duration_inj;
extern float total_consumption_inj;
#endif

// Чтение сохраненных данных из Preferences
void ReadPreferences() {
  total_run = preferences.getFloat("total_run", 0.0);
  total_time = preferences.getULong("total_time", 0);
  total_obd_inj_dur = preferences.getFloat("obd_inj_dur", 0.0);
  
#if defined(INJECTOR_ENABLED)
  total_duration_inj = preferences.getFloat("inj_dur", 0.0);
  total_consumption_inj = preferences.getFloat("inj_cons", 0.0);
#endif

  if (DEBUG_OUTPUT) {
    Serial.println("=== Данные из памяти ===");
    Serial.print("Общий пробег: ");
    Serial.print(total_run, 3);
    Serial.println(" км");
    Serial.print("Общее время: ");
    Serial.print(total_time / 60000.0, 1);
    Serial.println(" мин");
    Serial.print("Время открытия форсунок: ");
    Serial.print(total_obd_inj_dur, 1);
    Serial.println(" мс");
  }
}

// Сохранение данных в Preferences
void SavePreferences() {
  preferences.putFloat("total_run", total_run);
  preferences.putULong("total_time", total_time);
  preferences.putFloat("obd_inj_dur", total_obd_inj_dur);
  
#if defined(INJECTOR_ENABLED)
  preferences.putFloat("inj_dur", total_duration_inj);
  preferences.putFloat("inj_cons", total_consumption_inj);
#endif

  if (DEBUG_OUTPUT) {
    Serial.println("=== Данные сохранены ===");
    Serial.print("Общий пробег: ");
    Serial.print(total_run, 2);
    Serial.println(" км");
    Serial.print("Общее время: ");
    Serial.print(total_time / 60000.0, 1);
    Serial.println(" мин");
  }
}

// Сброс всех сохраненных данных
void clearData() {
  preferences.clear();
  
  // Сброс переменных текущей поездки
  current_run = 0;
  current_time = 0;
  trip_obd_inj_dur = 0;
  trip_obd_fuel_consumption = 0;
  
  // Сброс общих данных
  total_run = 0;
  total_time = 0;
  total_obd_inj_dur = 0;
  total_obd_fuel_consumption = 0;
  
#if defined(INJECTOR_ENABLED)
  total_duration_inj = 0;
  total_consumption_inj = 0;
#endif

  if (DEBUG_OUTPUT) {
    Serial.println("Все данные сброшены!");
  }
  
  // Показать подтверждение на дисплее
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_profont15_tr);
  u8g2.drawStr(20, 32, "DATA CLEARED");
  u8g2.sendBuffer();
  delay(2000);
}

#endif // STORAGE_H
