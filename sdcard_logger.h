// Опциональная функциональность: логирование на SD карту
// Запись данных OBD в CSV файл

#ifndef SDCARD_LOGGER_H
#define SDCARD_LOGGER_H

#if defined(SDCARD_ENABLED)

#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include "config.h"

extern File dataFile;
extern int fileNumber;
extern bool LoggingOn;

// Инициализация SD карты
bool initSDCard() {
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  
  if (!SD.begin(SD_CS)) {
    Serial.println("Ошибка инициализации SD карты");
    return false;
  }
  
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("SD карта не обнаружена");
    return false;
  }
  
  Serial.print("SD карта тип: ");
  if (cardType == CARD_MMC) {
    Serial.println("MMC");
  } else if (cardType == CARD_SD) {
    Serial.println("SDSC");
  } else if (cardType == CARD_SDHC) {
    Serial.println("SDHC");
  } else {
    Serial.println("Неизвестный");
  }
  
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("Размер SD: %lluMB\n", cardSize);
  
  return true;
}

// Запись заголовка CSV файла
void writeHeader() {
  if (!dataFile) return;
  
#ifdef LOGGING_FULL
  dataFile.print("TIME;INJ_OBD;INJ_HW;IGN;IAC;RPM;MAP;ECT;TPS;SPD;O2SENS;");
  dataFile.print("ASE;COLD;DET;O2LOOP;ENRICH;STARTER;IDLE;AC;NEUTRAL;MIX1;MIX2;");
  dataFile.print("AVG_SPD;LPK;LPH;TOTAL_FUEL;AVG_FUEL;CURR_RUN;TOTAL_RUN");
#else
  dataFile.print("TIME;INJ;IGN;IAC;RPM;MAP;ECT;TPS;SPD;O2SENS;");
  dataFile.print("AVG_SPD;LPH;TOTAL_FUEL;AVG_FUEL;CURR_RUN;TOTAL_RUN");
#endif
  
  dataFile.println();
  dataFile.flush();
  
  Serial.println("Заголовок записан в файл");
}

// Логирование данных
void logData() {
  if (!dataFile) return;
  
  // Временная метка
  dataFile.print(millis());
  dataFile.print(";");
  
  // Основные параметры
  dataFile.print(getOBDdata(OBD_INJ), 2);
  dataFile.print(";");
  
#if defined(INJECTOR_ENABLED)
  dataFile.print((float)INJ_TIME / 1000.0, 2);
  dataFile.print(";");
#endif
  
  dataFile.print(getOBDdata(OBD_IGN), 1);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_IAC), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_RPM), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_MAP), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_ECT), 1);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_TPS), 1);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_SPD), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_OXSENS), 2);
  dataFile.print(";");
  
#ifdef LOGGING_FULL
  // Все флаги
  dataFile.print(getOBDdata(OBD_FLAG_ASE), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_COLD), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_KNOCK), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_O2_LOOP), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_ENRICH), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_STARTER), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_IDLE), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_AC), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_NEUTRAL), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_MIXTURE1), 0);
  dataFile.print(";");
  dataFile.print(getOBDdata(OBD_FLAG_MIXTURE2), 0);
  dataFile.print(";");
#endif
  
  // Статистика
  dataFile.print(avg_speed, 1);
  dataFile.print(";");
  
#ifndef LOGGING_FULL
  dataFile.print(LPH, 2);
  dataFile.print(";");
#else
  dataFile.print(LPK, 2);
  dataFile.print(";");
  dataFile.print(LPH, 2);
  dataFile.print(";");
#endif
  
  dataFile.print(total_obd_fuel_consumption, 2);
  dataFile.print(";");
  dataFile.print(total_obd_avg_fuel_consumption, 2);
  dataFile.print(";");
  dataFile.print(current_run, 3);
  dataFile.print(";");
  dataFile.print(total_run, 3);
  
  dataFile.println();
  dataFile.flush();
}

// Открыть новый файл для логирования
bool openLogFile() {
  // Найти первый свободный номер файла
  while (SD.exists("/Data" + String(fileNumber) + ".csv")) {
    fileNumber++;
    if (fileNumber > 999) {
      Serial.println("Слишком много файлов!");
      return false;
    }
  }
  
  String fileName = "/Data" + String(fileNumber) + ".csv";
  dataFile = SD.open(fileName, FILE_WRITE);
  
  if (!dataFile) {
    Serial.println("Ошибка создания файла: " + fileName);
    return false;
  }
  
  Serial.println("Создан файл: " + fileName);
  writeHeader();
  return true;
}

// Закрыть файл логирования
void closeLogFile() {
  if (dataFile) {
    dataFile.close();
    Serial.println("Файл закрыт");
    fileNumber++;
  }
}

#endif // SDCARD_ENABLED

#endif // SDCARD_LOGGER_H
