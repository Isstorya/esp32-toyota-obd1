// Toyota OBD1 Scanner для ESP32
// Портировано для Toyota Vista SV30 1993 года
// Оригинальный код: talofer99, GadgetFreak
// ESP32 адаптация с улучшениями

#include <U8g2lib.h>
#include <Preferences.h>
#include <Wire.h>
#include "config.h"
#include "obd_decoder.h"
#include "storage.h"
#include "display.h"

#if defined(SDCARD_ENABLED)
#include "sdcard_logger.h"
#endif

// Глобальные переменные
Preferences preferences;
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// Кнопка переключения экранов
volatile bool buttonPressed = false;
volatile unsigned long lastButtonTime = 0;
volatile int buttonPressCount = 0;
unsigned long buttonReleaseTime = 0;

// Данные OBD
volatile uint8_t ToyotaNumBytes = 0;
volatile uint8_t ToyotaID = 0;
volatile uint8_t ToyotaData[TOYOTA_MAX_BYTES] = {0};
volatile uint16_t ToyotaFailBit = 0;
unsigned long t = 0;

// Статистика поездки
float current_run = 0;          // пробег текущей поездки (км)
float total_run = 0;            // общий пробег (км)
float total_avg_speed = 0;      // средняя скорость за все время
float avg_speed = 0;            // средняя скорость текущей поездки
unsigned long current_time = 0; // время текущей поездки (мс)
unsigned long total_time = 0;   // общее время (мс)

// Расход топлива по OBD
float cycle_obd_inj_dur = 0;
float trip_obd_inj_dur = 0;
float total_obd_inj_dur = 0;
float trip_obd_fuel_consumption = 0;
float total_obd_fuel_consumption = 0;
float trip_obd_avg_fuel_consumption = 0;
float total_obd_avg_fuel_consumption = 0;
float LPK = 0;  // л/100км
float LPH = 0;  // л/час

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

// SD карта (опционально)
#if defined(SDCARD_ENABLED)
#include "FS.h"
#include "SD.h"
#include "SPI.h"
File dataFile;
bool LoggingOn = false;
int fileNumber = 0;
#endif

byte CurrentDisplayIDX = 1;
bool flagNulSpeed = true;

// Прототипы функций
void IRAM_ATTR obdChangeState();
void IRAM_ATTR buttonISR();
float getOBDdata(byte OBDdataIDX);
void drawScreenSelector();
void ReadPreferences();
void SavePreferences();
void clearData();

#if defined(INJECTOR_ENABLED)
void IRAM_ATTR injectorISR();
void IRAM_ATTR injectorTimerISR();
#endif

void setup() {
  Serial.begin(115200);
  Serial.println("Toyota OBD1 Scanner для ESP32");
  Serial.println("Инициализация...");

  // Инициализация Preferences (замена EEPROM)
  preferences.begin("toyota-obd", false);
  ReadPreferences();

  // Инициализация дисплея I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 20, "Toyota OBD1");
  u8g2.drawStr(0, 35, "Vista SV30");
  u8g2.drawStr(0, 50, "Initializing...");
  u8g2.sendBuffer();
  delay(1000);

  // Настройка пинов
  pinMode(LED_PIN, OUTPUT);
  pinMode(ENGINE_DATA_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Настройка прерывания для OBD линии
  attachInterrupt(digitalPinToInterrupt(ENGINE_DATA_PIN), obdChangeState, CHANGE);

  // Настройка прерывания для кнопки
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

#if defined(INJECTOR_ENABLED)
  // Настройка прерывания для форсунок
  pinMode(INJECTOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INJECTOR_PIN), injectorISR, CHANGE);

  // Таймер для подсчета расхода по форсункам (каждую секунду)
  injectorTimer = timerBegin(0, 80, true); // 80 MHz / 80 = 1 MHz
  timerAttachInterrupt(injectorTimer, &injectorTimerISR, true);
  timerAlarmWrite(injectorTimer, 1000000, true); // 1 секунда
  timerAlarmEnable(injectorTimer);
#endif

#if defined(SDCARD_ENABLED)
  // Инициализация SD карты
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS)) {
    Serial.println("SD карта не найдена");
  } else {
    Serial.println("SD карта инициализирована");
    // Создание файла
    while (SD.exists("/Data" + String(fileNumber) + ".csv")) {
      fileNumber++;
    }
  }
#endif

  t = millis();
  CurrentDisplayIDX = 1;

  Serial.println("Инициализация завершена");
  Serial.print("Общий пробег: ");
  Serial.print(total_run, 2);
  Serial.println(" км");
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 20, "Ready!");
  u8g2.drawStr(0, 35, "Waiting for OBD");
  u8g2.sendBuffer();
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
      // Короткое нажатие - переключение экрана
      if (buttonPressCount == 1) {
        CurrentDisplayIDX++;
        if (CurrentDisplayIDX > 6) CurrentDisplayIDX = 1;
      } else if (buttonPressCount == 2) {
        // Двойное нажатие - включение/выключение логирования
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

      // Расчет времени открытия форсунок за цикл (мс)
      cycle_obd_inj_dur = getOBDdata(OBD_RPM) / 60000.0 * Ncyl * Ninjection * 
                          (float)diff_t * getOBDdata(OBD_INJ) / 2.0;

      // Обновление пробега
      current_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);
      total_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);

      // Обновление времени открытия форсунок
      trip_obd_inj_dur += cycle_obd_inj_dur;
      total_obd_inj_dur += cycle_obd_inj_dur;

      // Обновление времени
      total_time += diff_t;
      current_time += diff_t;

      // Расчет средних скоростей
      if (total_time > 0) {
        total_avg_speed = total_run / (float)total_time * 3600000.0;
      }
      if (current_time > 0) {
        avg_speed = current_run / (float)current_time * 3600000.0;
      }

      // Расчет расхода топлива
      trip_obd_fuel_consumption = trip_obd_inj_dur * Ls / 1000.0;
      total_obd_fuel_consumption = total_obd_inj_dur * Ls / 1000.0;

      if (current_run > 0.01) {
        trip_obd_avg_fuel_consumption = 100.0 * trip_obd_fuel_consumption / current_run;
      }
      if (total_run > 0.01) {
        total_obd_avg_fuel_consumption = 100.0 * total_obd_fuel_consumption / total_run;
      }

      // Мгновенный расход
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

  // Сохранение данных при остановке
  if (getOBDdata(OBD_SPD) == 0 && !flagNulSpeed) {
    SavePreferences();
    flagNulSpeed = true;
  }
  if (getOBDdata(OBD_SPD) != 0) {
    flagNulSpeed = false;
  }

#if defined(SDCARD_ENABLED)
  // Логирование данных каждые 500 мс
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
  if (currentTime - lastButtonTime > 50) { // Дебаунс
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
// Прерывание форсунки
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

// Таймер форсунки (каждую секунду)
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
