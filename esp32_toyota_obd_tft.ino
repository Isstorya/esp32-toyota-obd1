// Toyota OBD1 Scanner для ESP32 - TFT версия
// TFT 128x160 ST7735 + SD карта
// Портировано для Toyota Vista SV30 1993 года

#include <TFT_eSPI.h>
#include <SPI.h>
#include <Preferences.h>
#include "config_tft.h"
#include "obd_decoder.h"
#include "storage.h"
#include "display_tft.h"

#if defined(SDCARD_ENABLED)
#include "FS.h"
#include "SD.h"
File dataFile;
bool LoggingOn = false;
int fileNumber = 0;
#endif

// Глобальные переменные
Preferences preferences;
TFT_eSPI tft = TFT_eSPI();

// Кнопка переключения экранов
volatile bool buttonPressed = false;
volatile unsigned long lastButtonTime = 0;
volatile int buttonPressCount = 0;

// Данные OBD
volatile uint8_t ToyotaNumBytes = 0;
volatile uint8_t ToyotaID = 0;
volatile uint8_t ToyotaData[TOYOTA_MAX_BYTES] = {0};
volatile uint16_t ToyotaFailBit = 0;
unsigned long t = 0;

// Статистика поездки
float current_run = 0;
float total_run = 0;
float total_avg_speed = 0;
float avg_speed = 0;
unsigned long current_time = 0;
unsigned long total_time = 0;

// Расход топлива по OBD
float cycle_obd_inj_dur = 0;
float trip_obd_inj_dur = 0;
float total_obd_inj_dur = 0;
float trip_obd_fuel_consumption = 0;
float total_obd_fuel_consumption = 0;
float trip_obd_avg_fuel_consumption = 0;
float total_obd_avg_fuel_consumption = 0;
float LPK = 0;
float LPH = 0;

// Параметры форсунок (опционально)
#if defined(INJECTOR_ENABLED)
volatile unsigned long Injector_Open_Duration = 0;
volatile unsigned long INJ_TIME = 0;
volatile unsigned long InjectorTime1 = 0;
volatile unsigned long InjectorTime2 = 0;
volatile uint32_t num_injection = 0;
volatile float total_duration_inj = 0;
volatile float current_duration_inj = 0;
volatile float total_consumption_inj = 0;
volatile float current_consumption_inj = 0;
float LPH_INJ = 0;
hw_timer_t *injectorTimer = NULL;
#endif

byte CurrentDisplayIDX = 1;
bool flagNulSpeed = true;

// Прототипы функций
void IRAM_ATTR obdChangeState();
void IRAM_ATTR buttonISR();
float getOBDdata(byte OBDdataIDX);
void ReadPreferences();
void SavePreferences();
void clearData();

#if defined(INJECTOR_ENABLED)
void IRAM_ATTR injectorISR();
void IRAM_ATTR injectorTimerISR();
#endif

#if defined(SDCARD_ENABLED)
bool initSDCard();
void writeHeader();
void logData();
bool openLogFile();
void closeLogFile();
#endif

void setup() {
  Serial.begin(115200);
  Serial.println("Toyota OBD1 Scanner TFT Edition");
  Serial.println("Инициализация...");

  // Инициализация Preferences
  preferences.begin("toyota-obd", false);
  ReadPreferences();

  // Инициализация TFT дисплея
  initDisplay();
  
  // Настройка пинов
  pinMode(LED_PIN, OUTPUT);
  pinMode(ENGINE_DATA_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Настройка прерывания для OBD линии
  attachInterrupt(digitalPinToInterrupt(ENGINE_DATA_PIN), obdChangeState, CHANGE);

  // Настройка прерывания для кнопки
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

#if defined(INJECTOR_ENABLED)
  pinMode(INJECTOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INJECTOR_PIN), injectorISR, CHANGE);

  injectorTimer = timerBegin(0, 80, true);
  timerAttachInterrupt(injectorTimer, &injectorTimerISR, true);
  timerAlarmWrite(injectorTimer, 1000000, true);
  timerAlarmEnable(injectorTimer);
#endif

#if defined(SDCARD_ENABLED)
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(10, 60);
  tft.print("Initializing SD...");
  
  if (initSDCard()) {
    Serial.println("SD карта инициализирована");
    tft.setCursor(10, 75);
    tft.setTextColor(COLOR_VALUE, COLOR_BG);
    tft.print("SD Card: OK");
  } else {
    Serial.println("SD карта не найдена");
    tft.setCursor(10, 75);
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.print("SD Card: FAIL");
  }
  delay(1000);
#endif

  t = millis();
  CurrentDisplayIDX = 1;

  Serial.println("Инициализация завершена");
  Serial.print("Общий пробег: ");
  Serial.print(total_run, 2);
  Serial.println(" км");
  
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_VALUE, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(20, 60);
  tft.print("Ready!");
  tft.setCursor(10, 75);
  tft.print("Waiting for OBD...");
  delay(1000);
}

void loop() {
  unsigned long new_t;
  unsigned int diff_t;

  // Обработка нажатия кнопки
  if (buttonPressed) {
    unsigned long currentTime = millis();
    
    if (currentTime - lastButtonTime > 2000) {
      // Длинное нажатие - сброс данных
      clearData();
      buttonPressCount = 0;
    } else if (currentTime - lastButtonTime > 50) {
      if (buttonPressCount == 1) {
        // Одно нажатие - переключение экрана
        CurrentDisplayIDX++;
        if (CurrentDisplayIDX > 6) CurrentDisplayIDX = 1;
      } else if (buttonPressCount == 2) {
        // Двойное нажатие - логирование
#if defined(SDCARD_ENABLED)
        LoggingOn = !LoggingOn;
        if (LoggingOn && openLogFile()) {
          Serial.println("Логирование включено");
        } else if (!LoggingOn) {
          closeLogFile();
          Serial.println("Логирование выключено");
        }
#endif
      }
      buttonPressCount = 0;
    }
    
    buttonPressed = false;
  }

  // Обработка данных OBD
  if (ToyotaNumBytes > 0) {
    new_t = millis();
    
    if (new_t > t) {
      diff_t = new_t - t;

      cycle_obd_inj_dur = getOBDdata(OBD_RPM) / 60000.0 * Ncyl * Ninjection * 
                          (float)diff_t * getOBDdata(OBD_INJ) / 2.0;

      current_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);
      total_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);

      trip_obd_inj_dur += cycle_obd_inj_dur;
      total_obd_inj_dur += cycle_obd_inj_dur;

      total_time += diff_t;
      current_time += diff_t;

      if (total_time > 0) {
        total_avg_speed = total_run / (float)total_time * 3600000.0;
      }
      if (current_time > 0) {
        avg_speed = current_run / (float)current_time * 3600000.0;
      }

      trip_obd_fuel_consumption = trip_obd_inj_dur * Ls / 1000.0;
      total_obd_fuel_consumption = total_obd_inj_dur * Ls / 1000.0;

      if (current_run > 0.01) {
        trip_obd_avg_fuel_consumption = 100.0 * trip_obd_fuel_consumption / current_run;
      }
      if (total_run > 0.01) {
        total_obd_avg_fuel_consumption = 100.0 * total_obd_fuel_consumption / total_run;
      }

      float speed = getOBDdata(OBD_SPD);
      float rpm = getOBDdata(OBD_RPM);
      float inj = getOBDdata(OBD_INJ);
      
      if (speed > 1) {
        LPK = 100.0 / speed * (inj * rpm * Ls * 0.18);
      }
      LPH = inj * rpm * Ls * 0.18;

      t = new_t;
    }

    drawScreenSelector();
    ToyotaNumBytes = 0;
  }

  if (getOBDdata(OBD_SPD) == 0 && !flagNulSpeed) {
    SavePreferences();
    flagNulSpeed = true;
  }
  if (getOBDdata(OBD_SPD) != 0) {
    flagNulSpeed = false;
  }

#if defined(SDCARD_ENABLED)
  static unsigned long lastLogTime = 0;
  if (LoggingOn && dataFile && (millis() - lastLogTime > 500)) {
    logData();
    lastLogTime = millis();
  }
#endif

  delay(10);
}

// Прерывание OBD линии
void IRAM_ATTR obdChangeState() {
  static uint8_t ID, EData[TOYOTA_MAX_BYTES];
  static boolean InPacket = false;
  static unsigned long StartMS;
  static uint16_t BitCount;
  
  int state = digitalRead(ENGINE_DATA_PIN);
  digitalWrite(LED_PIN, state);
  
  if (!InPacket) {
    if (state == MY_HIGH) {
      StartMS = millis();
    } else {
      if ((millis() - StartMS) > (15 * 8)) {
        StartMS = millis();
        InPacket = true;
        BitCount = 0;
      }
    }
  } else {
    uint16_t bits = ((millis() - StartMS) + 1) / 8;
    StartMS = millis();
    
    while (bits > 0) {
      if (BitCount < 4) {
        if (BitCount == 0) ID = 0;
        ID >>= 1;
        if (state == MY_LOW) ID |= 0x08;
      } else {
        uint16_t bitpos = (BitCount - 4) % 11;
        uint16_t bytepos = (BitCount - 4) / 11;
        
        if (bitpos == 0) {
          if ((BitCount > 4) && (state != MY_HIGH)) {
            ToyotaFailBit = BitCount;
            InPacket = false;
            break;
          }
        } else if (bitpos < 9) {
          EData[bytepos] >>= 1;
          if (state == MY_LOW) EData[bytepos] |= 0x80;
        } else {
          if (state != MY_LOW) {
            ToyotaFailBit = BitCount;
            InPacket = false;
            break;
          }
          if ((bitpos == 10) && ((bits > 1) || (bytepos == (TOYOTA_MAX_BYTES - 1)))) {
            ToyotaNumBytes = 0;
            ToyotaID = ID;
            for (uint16_t i = 0; i <= bytepos; i++) {
              ToyotaData[i] = EData[i];
            }
            ToyotaNumBytes = bytepos + 1;
            if (bits >= 16) {
              BitCount = 0;
            } else {
              ToyotaFailBit = BitCount;
              InPacket = false;
            }
            break;
          }
        }
      }
      ++BitCount;
      --bits;
    }
  }
}

// Прерывание кнопки
void IRAM_ATTR buttonISR() {
  unsigned long currentTime = millis();
  if (currentTime - lastButtonTime > 50) {
    buttonPressed = true;
    if (currentTime - lastButtonTime < 300) {
      buttonPressCount++;
    } else {
      buttonPressCount = 1;
    }
    lastButtonTime = currentTime;
  }
}

#if defined(INJECTOR_ENABLED)
void IRAM_ATTR injectorISR() {
  if (digitalRead(INJECTOR_PIN) == LOW) {
    InjectorTime1 = micros();
  } else {
    InjectorTime2 = micros();
    if (InjectorTime2 > InjectorTime1) {
      unsigned long duration = InjectorTime2 - InjectorTime1;
      if (duration > 500 && duration < 15000) {
        Injector_Open_Duration += duration * Ncyl;
        INJ_TIME = duration;
        num_injection++;
      }
    }
  }
}

void IRAM_ATTR injectorTimerISR() {
  total_duration_inj += (float)Injector_Open_Duration / 1000.0;
  current_duration_inj += (float)Injector_Open_Duration / 1000.0;
  total_consumption_inj = total_duration_inj / 1000.0 * Ls * Ncyl;
  current_consumption_inj = current_duration_inj / 1000.0 * Ls * Ncyl;
  
  if (Injector_Open_Duration > 0) {
    LPH_INJ = (float)Injector_Open_Duration / 1000.0 * Ls * Ncyl / 2.0 * 1.2;
  }
  
  Injector_Open_Duration = 0;
}
#endif

#if defined(SDCARD_ENABLED)
bool initSDCard() {
  if (!SD.begin(SD_CS)) {
    return false;
  }
  
  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    return false;
  }
  
  Serial.print("SD карта тип: ");
  if (cardType == CARD_MMC) {
    Serial.println("MMC");
  } else if (cardType == CARD_SD) {
    Serial.println("SDSC");
  } else if (cardType == CARD_SDHC) {
    Serial.println("SDHC");
  }
  
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("Размер SD: %lluMB\n", cardSize);
  
  return true;
}

void writeHeader() {
  if (!dataFile) return;
  
  dataFile.print("TIME;INJ;IGN;IAC;RPM;MAP;ECT;TPS;SPD;O2SENS;");
  dataFile.print("AVG_SPD;LPH;TOTAL_FUEL;AVG_FUEL;CURR_RUN;TOTAL_RUN");
  dataFile.println();
  dataFile.flush();
}

void logData() {
  if (!dataFile) return;
  
  dataFile.print(millis()); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_INJ), 2); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_IGN), 1); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_IAC), 0); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_RPM), 0); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_MAP), 0); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_ECT), 1); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_TPS), 1); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_SPD), 0); dataFile.print(";");
  dataFile.print(getOBDdata(OBD_OXSENS), 2); dataFile.print(";");
  dataFile.print(avg_speed, 1); dataFile.print(";");
  dataFile.print(LPH, 2); dataFile.print(";");
  dataFile.print(total_obd_fuel_consumption, 2); dataFile.print(";");
  dataFile.print(total_obd_avg_fuel_consumption, 2); dataFile.print(";");
  dataFile.print(current_run, 3); dataFile.print(";");
  dataFile.print(total_run, 3);
  dataFile.println();
  dataFile.flush();
}

bool openLogFile() {
  while (SD.exists("/Data" + String(fileNumber) + ".csv")) {
    fileNumber++;
    if (fileNumber > 999) return false;
  }
  
  String fileName = "/Data" + String(fileNumber) + ".csv";
  dataFile = SD.open(fileName, FILE_WRITE);
  
  if (!dataFile) {
    return false;
  }
  
  Serial.println("Создан файл: " + fileName);
  writeHeader();
  return true;
}

void closeLogFile() {
  if (dataFile) {
    dataFile.close();
    fileNumber++;
  }
}
#endif

void clearData() {
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_ERROR, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(20, 60);
  tft.print("DATA CLEARED");
  
  preferences.clear();
  
  current_run = 0;
  current_time = 0;
  trip_obd_inj_dur = 0;
  trip_obd_fuel_consumption = 0;
  total_run = 0;
  total_time = 0;
  total_obd_inj_dur = 0;
  total_obd_fuel_consumption = 0;
  
  Serial.println("Все данные сброшены!");
  delay(2000);
}
