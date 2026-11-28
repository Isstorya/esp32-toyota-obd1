// Функции работы с Preferences (замена EEPROM)
// Сохранение статистики в энергонезависимую память ESP32
// Версия для TFT

#ifndef STORAGE_H
#define STORAGE_H

#include <Preferences.h>
#include "config_tft.h"

extern Preferences preferences;
extern float total_run;
extern unsigned long total_time;
extern float total_obd_inj_dur;
extern float trip_obd_inj_dur;
extern float total_obd_fuel_consumption;
extern float current_run;
extern unsigned long current_time;
extern float trip_obd_fuel_consumption;
extern float since_reset_run;
extern unsigned long since_reset_time;
extern float since_reset_obd_inj_dur;

#if defined(INJECTOR_ENABLED)
extern volatile float total_duration_inj;
extern volatile float total_consumption_inj;
#endif

// Чтение сохраненных данных из Preferences
void ReadPreferences() {
  total_run = preferences.getFloat("total_run", 0.0);
  total_time = preferences.getULong("total_time", 0);
  total_obd_inj_dur = preferences.getFloat("obd_inj_dur", 0.0);
  since_reset_run = preferences.getFloat("session_run", 0.0);
  since_reset_time = preferences.getULong("session_time", 0);
  since_reset_obd_inj_dur = preferences.getFloat("session_inj", 0.0);
  
#if defined(INJECTOR_ENABLED)
  total_duration_inj = preferences.getFloat("inj_dur", 0.0);
  total_consumption_inj = preferences.getFloat("inj_cons", 0.0);
#endif

#if DEBUG_OUTPUT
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
#endif
}

// Сохранение данных в Preferences
void SavePreferences() {
  preferences.putFloat("total_run", total_run);
  preferences.putULong("total_time", total_time);
  preferences.putFloat("obd_inj_dur", total_obd_inj_dur);
  preferences.putFloat("session_run", since_reset_run);
  preferences.putULong("session_time", since_reset_time);
  preferences.putFloat("session_inj", since_reset_obd_inj_dur);
  
#if defined(INJECTOR_ENABLED)
  preferences.putFloat("inj_dur", total_duration_inj);
  preferences.putFloat("inj_cons", total_consumption_inj);
#endif

#if DEBUG_OUTPUT
  Serial.println("=== Данные сохранены ===");
  Serial.print("Общий пробег: ");
  Serial.print(total_run, 2);
  Serial.println(" км");
  Serial.print("Общее время: ");
  Serial.print(total_time / 60000.0, 1);
  Serial.println(" мин");
#endif
}

// clearData() определена в main.cpp (для доступа к tft)

#endif // STORAGE_H
