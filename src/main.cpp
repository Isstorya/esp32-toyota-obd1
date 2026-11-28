// Toyota OBD1 Scanner для ESP32 - TFT версия - PlatformIO
// TFT 128x160 ST7735 + SD карта
// Портировано для Toyota Vista SV30 1993 года

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <Preferences.h>
#include <errno.h>
#include "config_tft.h"
#include "obd_decoder.h"
#include "storage.h"
#include "display_tft.h"
#include "web_ui.h"

#if defined(SDCARD_ENABLED)
#include "FS.h"
#include "SD.h"
#if !defined(DEMO_MODE)
File allTimeFile;
File sinceResetFile;
File currentTripFile;
char resetArchivePath[24] = {0};
char tripArchivePath[24] = {0};
bool sdReady = false;
#endif
#endif
bool LoggingOn = false;
bool sdFault = false;
bool sdMissing = false;
bool wifiReady = false;

// Глобальные переменные
Preferences preferences;
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);

// Кнопка переключения экранов
volatile bool buttonPressed = false;
volatile unsigned long lastButtonTime = 0;
volatile int buttonPressCount = 0;
static portMUX_TYPE buttonMux = portMUX_INITIALIZER_UNLOCKED;

// Данные OBD
volatile uint8_t ToyotaNumBytes = 0;
volatile uint8_t ToyotaID = 0;
volatile uint8_t ToyotaData[TOYOTA_MAX_BYTES] = {0};
volatile uint16_t ToyotaFailBit = 0;
volatile uint32_t ToyotaPacketCount = 0;
volatile uint32_t ToyotaErrorCount = 0;

// Снимок последнего пакета. Пишется только из loop() под критической секцией,
// чтобы ISR не мог обновить массив посреди расчётов и отрисовки.
uint8_t obdSnapshot[TOYOTA_MAX_BYTES] = {0};
uint8_t obdSnapshotLen = 0;
static portMUX_TYPE obdMux = portMUX_INITIALIZER_UNLOCKED;

unsigned long t = 0;
unsigned long lastObdUpdateMs = 0;

// Статистика поездки
float current_run = 0;
float total_run = 0;
float total_avg_speed = 0;
float avg_speed = 0;
unsigned long current_time = 0;
unsigned long total_time = 0;
unsigned long since_reset_time = 0;
float since_reset_run = 0;
float since_reset_avg_speed = 0;
float since_reset_obd_inj_dur = 0;
float since_reset_fuel_consumption = 0;
float since_reset_avg_fuel_consumption = 0;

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
void ReadPreferences();
void SavePreferences();
void clearData();
bool takeObdSnapshot();
int takeButtonPressCount();
void clearButtonPressCount();

#if defined(INJECTOR_ENABLED)
void IRAM_ATTR injectorISR();
void IRAM_ATTR injectorTimerISR();
#endif

#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
bool initSDCard();
bool initLogFiles();
bool openAppendLog(File &file, const char *path);
bool archiveLogsForReset();
bool archivePreviousTripFile();
void closeLogFiles();
void markSdFault(const char *reason);
void rollbackLogsAfterFailedNvs();
bool writeLogHeader(File &file);
bool logData();
bool flushLogFiles();
#endif

#if defined(DEMO_MODE)
void updateDemoData();
#endif

void setup() {
  Serial.begin(115200);
  Serial.println("Toyota OBD1 Scanner TFT Edition");
  Serial.println("Инициализация...");

  // NVS хранит накопительные значения только в рабочем режиме.
#if !defined(DEMO_MODE)
  preferences.begin("toyota-obd", false);
  ReadPreferences();
#else
  Serial.println("DEMO_MODE: накопления NVS не загружаются и не сохраняются");
#endif
  total_obd_fuel_consumption = total_obd_inj_dur * Ls / 1000.0;
  total_obd_avg_fuel_consumption = total_run > 0.01
      ? 100.0 * total_obd_fuel_consumption / total_run : 0;
  total_avg_speed = total_time > 0
      ? total_run / (float)total_time * 3600000.0 : 0;
  since_reset_fuel_consumption = since_reset_obd_inj_dur * Ls / 1000.0;
  since_reset_avg_fuel_consumption = since_reset_run > 0.01
      ? 100.0 * since_reset_fuel_consumption / since_reset_run : 0;
  since_reset_avg_speed = since_reset_time > 0
      ? since_reset_run / (float)since_reset_time * 3600000.0 : 0;

  // Инициализация TFT дисплея
  initDisplay();

  // Веб-панель телефона работает через собственную Wi-Fi точку доступа ESP32.
  webUiBegin();
  Serial.printf("Heap after web UI: free=%lu max=%lu\n",
                (unsigned long)ESP.getFreeHeap(),
                (unsigned long)ESP.getMaxAllocHeap());

  // Настройка пинов
  pinMode(LED_PIN, OUTPUT);
  pinMode(ENGINE_DATA_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // В демо-режиме вход OBD инициализировать не нужно.
#if !defined(DEMO_MODE)
  attachInterrupt(digitalPinToInterrupt(ENGINE_DATA_PIN), obdChangeState, CHANGE);
#endif

  // Настройка прерывания для кнопки
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

#if defined(INJECTOR_ENABLED)
  pinMode(INJECTOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INJECTOR_PIN), injectorISR, CHANGE);

  injectorTimer = timerBegin(1000000);
  timerAttachInterrupt(injectorTimer, &injectorTimerISR);
  timerAlarm(injectorTimer, 1000000, true, 0);
#endif

#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  tft.setTextSize(1);
  tft.setCursor(10, 60);
  tft.print("Initializing SD...");
  
  const bool sdCardOk = initSDCard();
  if (sdCardOk && initLogFiles()) {
    LoggingOn = true;
    sdFault = false;
    sdMissing = false;
    Serial.println("SD карта инициализирована");
    tft.setCursor(10, 75);
    tft.setTextColor(COLOR_VALUE, COLOR_BG);
    tft.print("SD Card: OK");
  } else {
    LoggingOn = false;
    if (!sdCardOk) {
      sdFault = false;
      sdMissing = true;
      Serial.println("SD карта не найдена");
      tft.setCursor(10, 75);
      tft.setTextColor(COLOR_ERROR, COLOR_BG);
      tft.print("SD Card: FAIL");
    } else {
      sdFault = true;
      sdMissing = false;
      Serial.println("SD карта есть, но журналы не открылись");
      tft.setCursor(10, 75);
      tft.setTextColor(COLOR_ERROR, COLOR_BG);
      tft.print("SD LOG: FAIL");
    }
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
#if defined(DEMO_MODE)
  tft.print("DEMO MODE");
  Serial.println("ДЕМО-режим: используются синтетические данные, OBD и SD отключены");
#else
  tft.print("Waiting for OBD...");
#endif
  delay(1000);
}

// Копирует принятый ISR пакет в снимок и сбрасывает счётчик байт.
// Вызывается только из loop(); критическая секция защищает от ISR на другом ядре.
bool takeObdSnapshot() {
  bool havePacket = false;

  portENTER_CRITICAL(&obdMux);
  uint8_t len = ToyotaNumBytes;
  if (len > 0) {
    if (len > TOYOTA_MAX_BYTES) len = TOYOTA_MAX_BYTES;
    for (uint8_t i = 0; i < len; ++i) {
      obdSnapshot[i] = ToyotaData[i];
    }
    // Хвост старого пакета не должен просачиваться в короткий новый пакет.
    for (uint8_t i = len; i < TOYOTA_MAX_BYTES; ++i) {
      obdSnapshot[i] = 0;
    }
    obdSnapshotLen = len;
    ToyotaNumBytes = 0;
    havePacket = true;
  }
  portEXIT_CRITICAL(&obdMux);

  return havePacket;
}

int takeButtonPressCount() {
  portENTER_CRITICAL(&buttonMux);
  const int count = buttonPressCount;
  buttonPressCount = 0;
  portEXIT_CRITICAL(&buttonMux);
  return count;
}

void clearButtonPressCount() {
  portENTER_CRITICAL(&buttonMux);
  buttonPressCount = 0;
  portEXIT_CRITICAL(&buttonMux);
}

float getOBDdata(uint8_t OBDdataIDX) {
  return decodeObdValue(OBDdataIDX, obdSnapshot, obdSnapshotLen);
}

void loop() {
  unsigned long new_t;
  unsigned int diff_t;

  webUiHandleClient();

  // Ждём окончания окна двойного нажатия, затем обрабатываем действие.
  static bool longPressHandled = false;
  static bool holdFeedback = false;
  static unsigned long lastHoldDraw = 0;
  static unsigned long ignoreClickUntil = 0;
  static unsigned long lastScreenUpdate = 0;
  const unsigned long now = millis();
  const bool buttonDown = digitalRead(BUTTON_PIN) == LOW;
  const unsigned long pressTime = lastButtonTime;
  const bool pressActive = buttonPressed && pressTime != 0;
  const unsigned long holdMs = now - pressTime;

  if (buttonDown && pressActive && !longPressHandled) {
    if (holdMs >= 500) {
      // Долгое удержание больше не считается одиночным нажатием.
      clearButtonPressCount();
      if (!holdFeedback) {
        holdFeedback = true;
        lastHoldDraw = now;
        drawHoldProgress(0);
      }

      if (holdMs >= 2000) {
        holdFeedback = false;
        clearData();
        clearButtonPressCount();
        longPressHandled = true;
        ignoreClickUntil = millis() + 500;
      } else if (now - lastHoldDraw >= 100) {
        int percent = (int)((holdMs * 100) / 2000);
        drawHoldProgress(percent > 100 ? 100 : percent);
        lastHoldDraw = now;
      }
    }
  }

  if (!buttonDown) {
    if (holdMs >= 500 || longPressHandled) {
      clearButtonPressCount();
    }
    if (holdFeedback) {
      holdFeedback = false;
      drawScreenSelector();
      lastScreenUpdate = millis();
    }
    portENTER_CRITICAL(&buttonMux);
    if (lastButtonTime == pressTime) {
      buttonPressed = false;
    }
    portEXIT_CRITICAL(&buttonMux);
    longPressHandled = false;
  }

  if (now < ignoreClickUntil) {
    clearButtonPressCount();
  } else if (!buttonDown && lastButtonTime != 0 &&
             now - lastButtonTime > 350) {
    const int presses = takeButtonPressCount();
    if (presses == 1) {
      CurrentDisplayIDX++;
      if (CurrentDisplayIDX > 8) CurrentDisplayIDX = 1;
      drawScreenSelector();
      lastScreenUpdate = millis();
    } else if (presses >= 2) {
#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
      if (sdReady) {
        if (flushLogFiles()) {
          Serial.println("Логи записаны на SD");
        } else {
          markSdFault("flush по кнопке не удался");
        }
      }
#endif
    }
  }

#if defined(DEMO_MODE)
  static unsigned long lastDemoUpdate = 0;
  if (millis() - lastDemoUpdate >= 250) {
    updateDemoData();
    lastDemoUpdate = millis();
  }
  static unsigned long lastDemoLog = 0;
  if (millis() - lastDemoLog >= 1000) {
    Serial.printf("DEMO data: RPM=%0.0f SPD=%0.0f ECT=%0.1f TPS=%0.1f\n",
                  getOBDdata(OBD_RPM), getOBDdata(OBD_SPD),
                  getOBDdata(OBD_ECT), getOBDdata(OBD_TPS));
    lastDemoLog = millis();
  }
#endif

  // Обработка данных OBD
  if (takeObdSnapshot()) {
    new_t = millis();
    lastObdUpdateMs = new_t;

    if (new_t > t) {
      diff_t = new_t - t;

      cycle_obd_inj_dur = getOBDdata(OBD_RPM) / 60000.0 * Ncyl * Ninjection *
                          (float)diff_t * getOBDdata(OBD_INJ) / 2.0;

      current_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);
      total_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);
      since_reset_run += (float)diff_t / 3600000.0 * getOBDdata(OBD_SPD);

      trip_obd_inj_dur += cycle_obd_inj_dur;
      total_obd_inj_dur += cycle_obd_inj_dur;
      since_reset_obd_inj_dur += cycle_obd_inj_dur;

      total_time += diff_t;
      current_time += diff_t;
      since_reset_time += diff_t;

      if (total_time > 0) {
        total_avg_speed = total_run / (float)total_time * 3600000.0;
      }
      if (since_reset_time > 0) {
        since_reset_avg_speed = since_reset_run / (float)since_reset_time * 3600000.0;
      }
      if (current_time > 0) {
        avg_speed = current_run / (float)current_time * 3600000.0;
      }

      trip_obd_fuel_consumption = trip_obd_inj_dur * Ls / 1000.0;
      total_obd_fuel_consumption = total_obd_inj_dur * Ls / 1000.0;
      since_reset_fuel_consumption = since_reset_obd_inj_dur * Ls / 1000.0;

      if (current_run > 0.01) {
        trip_obd_avg_fuel_consumption = 100.0 * trip_obd_fuel_consumption / current_run;
      }
      if (total_run > 0.01) {
        total_obd_avg_fuel_consumption = 100.0 * total_obd_fuel_consumption / total_run;
      }
      if (since_reset_run > 0.01) {
        since_reset_avg_fuel_consumption = 100.0 * since_reset_fuel_consumption / since_reset_run;
      }

      float speed = getOBDdata(OBD_SPD);
      float rpm = getOBDdata(OBD_RPM);
      float inj = getOBDdata(OBD_INJ);

      // Литры в час: INJ(мс) * RPM * Ls(л/с) * коэффициент цилиндров
      const float fuelFactor = fuelFlowFactor(Ncyl, Ninjection);
      if (speed > 1) {
        LPK = 100.0 / speed * (inj * rpm * Ls * fuelFactor);
      }
      LPH = inj * rpm * Ls * fuelFactor;

      t = new_t;
    }

    if (!holdFeedback) {
      drawScreenSelector();
      lastScreenUpdate = millis();
    }
  }

  // Обновляем экран по таймеру, даже если пакет OBD ещё не пришёл.
  if (!holdFeedback && millis() - lastScreenUpdate > 500) {  // Обновление каждые 500мс
    drawScreenSelector();
    lastScreenUpdate = millis();
  }

#if !defined(DEMO_MODE)
  if (obdFieldValid(OBD_SPD, obdSnapshotLen) && getOBDdata(OBD_SPD) == 0 &&
      !flagNulSpeed) {
    SavePreferences();
    flagNulSpeed = true;
  }
  if (getOBDdata(OBD_SPD) != 0) {
    flagNulSpeed = false;
  }

#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
  static unsigned long lastLogTime = 0;
  if (LoggingOn && sdReady && lastObdUpdateMs > 0 &&
      millis() - lastObdUpdateMs < 3000 && millis() - lastLogTime >= 1000) {
    (void)logData();
    lastLogTime = millis();
  }
  static unsigned long lastLogFlush = 0;
  if (sdReady && millis() - lastLogFlush >= 3000) {
    if (!flushLogFiles()) {
      markSdFault("не удалось сбросить CSV на SD");
    }
    lastLogFlush = millis();
  }
#endif

  static unsigned long lastPreferencesSave = 0;
  if (lastObdUpdateMs > 0 && millis() - lastObdUpdateMs < 3000 &&
      millis() - lastPreferencesSave >= 60000) {
    SavePreferences();
    lastPreferencesSave = millis();
  }
#endif

  static unsigned long lastDiagPrint = 0;
  if (millis() - lastDiagPrint >= 5000) {
    const long age = lastObdUpdateMs == 0 ? -1 : (long)(millis() - lastObdUpdateMs);
    Serial.printf("OBD: packets=%lu errors=%lu id=%u fail=%u age=%ld ms\n",
                  (unsigned long)ToyotaPacketCount,
                  (unsigned long)ToyotaErrorCount,
                  (unsigned int)ToyotaID, (unsigned int)ToyotaFailBit, age);
    lastDiagPrint = millis();
  }

  delay(10);
}

#if defined(DEMO_MODE)
// Формируем тестовый пакет в том же сыром формате, который ожидает декодер OBD.
void updateDemoData() {
  static uint16_t phase = 0;
  phase = (phase + 7) % 360;

  const float wave = (sinf(phase * 0.0174533f) + 1.0f) * 0.5f;
  const uint8_t speed = (uint8_t)(wave * 110.0f);
  const uint8_t rpm = (uint8_t)(35.0f + wave * 105.0f); // 875–3500 об/мин

  portENTER_CRITICAL(&obdMux);
  ToyotaData[OBD_INJ] = (uint8_t)(16.0f + wave * 24.0f); // 2–5 мс
  ToyotaData[OBD_IGN] = (uint8_t)(95.0f + wave * 25.0f);
  ToyotaData[OBD_IAC] = (uint8_t)(60.0f + wave * 100.0f);
  ToyotaData[OBD_RPM] = rpm;
  ToyotaData[OBD_MAP] = (uint8_t)(15.0f + wave * 35.0f);
  ToyotaData[OBD_ECT] = 160;
  ToyotaData[OBD_TPS] = (uint8_t)(10.0f + wave * 150.0f);
  ToyotaData[OBD_SPD] = speed;
  ToyotaData[OBD_OXSENS] = (uint8_t)(30.0f + wave * 20.0f);

  ToyotaData[11] = (1U << 5) | ((phase % 120 < 60) ? (1U << 1) : 0);
  ToyotaData[12] = (rpm < 45 ? (1U << 1) : 0) | ((phase % 180 < 90) ? (1U << 2) : 0);
  ToyotaData[13] = (phase % 240 < 120) ? (1U << 3) : 0;
  ToyotaData[14] = ((phase % 90 < 45) ? (1U << 4) : 0) |
                    ((phase % 90 >= 45) ? (1U << 5) : 0);

  ToyotaNumBytes = 15;
  ToyotaPacketCount = ToyotaPacketCount + 1;
  portEXIT_CRITICAL(&obdMux);
}
#endif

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
    const unsigned long gap = millis() - StartMS;
    StartMS = millis();

    // Защита от зависания: один фронт не должен тянуть сотни бит.
    // 4096 мс при 8 мс/бит — это 512 бит; проверяем gap до сужения типа.
    if (gap > 4096) {
      portENTER_CRITICAL_ISR(&obdMux);
      ToyotaFailBit = BitCount;
      ToyotaErrorCount = ToyotaErrorCount + 1;
      portEXIT_CRITICAL_ISR(&obdMux);
      InPacket = false;
      return;
    }

    uint16_t bits = (gap + 1) / 8;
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
            portENTER_CRITICAL_ISR(&obdMux);
            ToyotaFailBit = BitCount;
            ToyotaErrorCount = ToyotaErrorCount + 1;
            portEXIT_CRITICAL_ISR(&obdMux);
            InPacket = false;
            break;
          }
        } else if (bitpos < 9) {
          EData[bytepos] >>= 1;
          if (state == MY_LOW) EData[bytepos] |= 0x80;
        } else {
          if (state != MY_LOW) {
            portENTER_CRITICAL_ISR(&obdMux);
            ToyotaFailBit = BitCount;
            ToyotaErrorCount = ToyotaErrorCount + 1;
            portEXIT_CRITICAL_ISR(&obdMux);
            InPacket = false;
            break;
          }
          if ((bitpos == 10) && ((bits > 1) || (bytepos == (TOYOTA_MAX_BYTES - 1)))) {
            portENTER_CRITICAL_ISR(&obdMux);
            ToyotaFailBit = 0;
            ToyotaID = ID;
            for (uint16_t i = 0; i <= bytepos; i++) {
              ToyotaData[i] = EData[i];
            }
            ToyotaNumBytes = bytepos + 1;
            ToyotaPacketCount = ToyotaPacketCount + 1;
            portEXIT_CRITICAL_ISR(&obdMux);
            if (bits >= 16) {
              BitCount = 0;
            } else {
              // Кадр уже принят; короткая пауза перед следующим пакетом —
              // это не ошибка текущего кадра.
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
  const unsigned long currentTime = millis();
  if (currentTime - lastButtonTime > 50) {
    portENTER_CRITICAL_ISR(&buttonMux);
    buttonPressed = true;
    if (currentTime - lastButtonTime < 300) {
      buttonPressCount = buttonPressCount + 1;
    } else {
      buttonPressCount = 1;
    }
    lastButtonTime = currentTime;
    portEXIT_CRITICAL_ISR(&buttonMux);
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
        num_injection = num_injection + 1;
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

#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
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

bool writeLogHeader(File &file) {
  static const char header[] =
      "UPTIME_MS;INJ_MS;IGN_DEG;IAC_PCT;RPM;AIR_GS;ECT_C;TPS_PCT;SPEED_KMH;O2;LPH;LP100;TRIP_KM;TRIP_TIME_MS;SESSION_KM;SESSION_TIME_MS;SESSION_FUEL_L;ALLTIME_KM;ALLTIME_TIME_MS;ALLTIME_FUEL_L\r\n";
  if (!file) return false;
  errno = 0;
  const bool ok = file.write((const uint8_t *)header, sizeof(header) - 1) ==
                  sizeof(header) - 1;
  if (ok) file.flush();
  return ok && errno == 0;
}

bool openAppendLog(File &file, const char *path) {
  file = SD.open(path, FILE_APPEND);
  if (!file) return false;
  if (file.size() == 0 && !writeLogHeader(file)) {
    file.close();
    return false;
  }
  return true;
}

bool initLogFiles() {
  const char *tripPath = "/CURRENT_TRIP.CSV";
  if (!archivePreviousTripFile()) return false;

  const bool allTimeOk = openAppendLog(allTimeFile, "/ALLTIME.CSV");
  const bool sinceResetOk = openAppendLog(sinceResetFile, "/SINCE_RESET.CSV");
  const bool currentTripOk = openAppendLog(currentTripFile, tripPath);
  if (!allTimeOk || !sinceResetOk || !currentTripOk) {
    if (allTimeFile) allTimeFile.close();
    if (sinceResetFile) sinceResetFile.close();
    if (currentTripFile) currentTripFile.close();
    return false;
  }

  sdReady = true;
  sdFault = false;
  sdMissing = false;
  Serial.println("Логи: ALLTIME.CSV, SINCE_RESET.CSV, CURRENT_TRIP.CSV");
  return true;
}

bool archivePreviousTripFile() {
  const char *currentPath = "/CURRENT_TRIP.CSV";
  if (!SD.exists(currentPath)) return true;

  char archivePath[24];
  for (uint16_t index = 1; index <= 9999; ++index) {
    snprintf(archivePath, sizeof(archivePath), "/TRIP_%04u.CSV",
             (unsigned)index);
    if (!SD.exists(archivePath)) {
      if (SD.rename(currentPath, archivePath)) {
        Serial.printf("Предыдущая поездка сохранена: %s\n", archivePath);
        return true;
      }
      return false;
    }
  }
  return false;
}

void closeLogFiles() {
  if (allTimeFile) allTimeFile.close();
  if (sinceResetFile) sinceResetFile.close();
  if (currentTripFile) currentTripFile.close();
}

void markSdFault(const char *reason) {
  if (!sdFault) {
    Serial.printf("SD ERROR: %s\n", reason);
  }
  sdFault = true;
  sdMissing = false;
  sdReady = false;
  LoggingOn = false;
  closeLogFiles();
}

bool findArchivePath(const char *prefix, char *path, size_t pathSize) {
  for (uint16_t index = 1; index <= 9999; ++index) {
    snprintf(path, pathSize, "/%s_%04u.CSV", prefix, (unsigned)index);
    if (!SD.exists(path)) return true;
  }
  return false;
}

bool reopenCurrentLogs() {
  const bool resetOk = openAppendLog(sinceResetFile, "/SINCE_RESET.CSV");
  const bool tripOk = openAppendLog(currentTripFile, "/CURRENT_TRIP.CSV");
  if (!resetOk || !tripOk) {
    markSdFault("не удалось переоткрыть текущие CSV");
    return false;
  }
  return true;
}

bool archiveLogsForReset() {
  if (!sdReady || !sinceResetFile || !currentTripFile) return false;
  resetArchivePath[0] = '\0';
  tripArchivePath[0] = '\0';
  if (!flushLogFiles()) {
    markSdFault("flush перед сбросом не удался");
    return false;
  }

  char resetPath[24];
  char tripPath[24];
  if (!findArchivePath("RESET", resetPath, sizeof(resetPath)) ||
      !findArchivePath("TRIP", tripPath, sizeof(tripPath))) {
    Serial.println("Сброс отменён: нет свободного имени архива");
    return false;
  }

  sinceResetFile.close();
  currentTripFile.close();

  if (!SD.rename("/SINCE_RESET.CSV", resetPath)) {
    Serial.println("Сброс отменён: не удалось переименовать SINCE_RESET.CSV");
    if (!reopenCurrentLogs()) return false;
    return false;
  }

  if (!SD.rename("/CURRENT_TRIP.CSV", tripPath)) {
    const bool rolledBack = SD.rename(resetPath, "/SINCE_RESET.CSV");
    Serial.printf("Сброс отменён: CURRENT_TRIP.CSV; откат %s\n",
                  rolledBack ? "успешен" : "НЕ УДАЛСЯ");
    if (!rolledBack) {
      markSdFault("откат RESET-архива не удался");
      return false;
    }
    if (!reopenCurrentLogs()) return false;
    return false;
  }

  if (!reopenCurrentLogs()) return false;
  snprintf(resetArchivePath, sizeof(resetArchivePath), "%s", resetPath);
  snprintf(tripArchivePath, sizeof(tripArchivePath), "%s", tripPath);
  Serial.printf("Сброс: %s, %s\n", resetPath, tripPath);
  return true;
}

void rollbackLogsAfterFailedNvs() {
  if (!sdReady || resetArchivePath[0] == '\0' || tripArchivePath[0] == '\0') {
    return;
  }

  if (sinceResetFile) sinceResetFile.close();
  if (currentTripFile) currentTripFile.close();
  SD.remove("/SINCE_RESET.CSV");
  SD.remove("/CURRENT_TRIP.CSV");

  const bool resetOk = SD.rename(resetArchivePath, "/SINCE_RESET.CSV");
  const bool tripOk = SD.rename(tripArchivePath, "/CURRENT_TRIP.CSV");
  if (!resetOk || !tripOk) {
    markSdFault("не удалось вернуть журналы после ошибки NVS");
    return;
  }

  if (!reopenCurrentLogs()) return;
  resetArchivePath[0] = '\0';
  tripArchivePath[0] = '\0';
  Serial.println("NVS не очищена: журналы возвращены на место");
}

bool writeLogRow(File &file) {
  if (!file) return false;

  char line[320];
  const int len = snprintf(
      line, sizeof(line),
      "%lu;%.2f;%.1f;%.1f;%.0f;%.1f;%.1f;%.1f;%.0f;%.2f;%.2f;%.2f;"
      "%.3f;%lu;%.3f;%lu;%.3f;%.3f;%lu;%.3f\r\n",
      millis(),
      getOBDdata(OBD_INJ), getOBDdata(OBD_IGN), getOBDdata(OBD_IAC),
      getOBDdata(OBD_RPM), getOBDdata(OBD_MAP), getOBDdata(OBD_ECT),
      getOBDdata(OBD_TPS), getOBDdata(OBD_SPD), getOBDdata(OBD_OXSENS),
      LPH, LPK, current_run, current_time, since_reset_run, since_reset_time,
      since_reset_fuel_consumption, total_run, total_time,
      total_obd_fuel_consumption);

  if (len <= 0 || (size_t)len >= sizeof(line)) return false;
  errno = 0;
  const size_t written = file.write((const uint8_t *)line, (size_t)len);
  return written == (size_t)len && errno == 0;
}

bool logData() {
  if (!sdReady) return false;
  if (!writeLogRow(allTimeFile) || !writeLogRow(sinceResetFile) ||
      !writeLogRow(currentTripFile)) {
    markSdFault("не удалось записать CSV");
    return false;
  }
  return true;
}

bool flushOne(File &file) {
  if (!file) return false;
  errno = 0;
  file.flush();
  // File::flush() в arduino-esp32 не возвращает результат, поэтому
  // проверяем errno после fflush/fsync внутри VFS.
  return errno == 0;
}

bool flushLogFiles() {
  bool ok = true;
  if (allTimeFile && !flushOne(allTimeFile)) ok = false;
  if (sinceResetFile && !flushOne(sinceResetFile)) ok = false;
  if (currentTripFile && !flushOne(currentTripFile)) ok = false;
  return ok;
}
#endif

void clearData() {
#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
  if (!sdReady || !archiveLogsForReset()) {
    tft.fillScreen(COLOR_BG);
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setTextSize(1);
    tft.setCursor(12, 64);
    tft.print("SD ERROR - RESET ABORTED");
    Serial.println("Сброс отменён: не удалось заархивировать журналы");
    delay(1500);
    return;
  }
#endif

#if !defined(DEMO_MODE)
  if (!preferences.clear()) {
#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
    rollbackLogsAfterFailedNvs();
#endif
    tft.fillScreen(COLOR_BG);
    tft.setTextColor(COLOR_ERROR, COLOR_BG);
    tft.setTextSize(1);
    tft.setCursor(12, 64);
    tft.print("NVS RESET FAILED");
    Serial.println("Сброс отменён: Preferences.clear() завершился ошибкой");
    delay(1500);
    return;
  }
#if defined(SDCARD_ENABLED) && !defined(DEMO_MODE)
  resetArchivePath[0] = '\0';
  tripArchivePath[0] = '\0';
#endif
#endif

  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_ERROR, COLOR_BG);
  tft.setTextSize(2);
  tft.setCursor(20, 54);
  tft.print("ALL DATA");
  tft.setCursor(30, 78);
  tft.print("RESET");

  current_run = 0;
  current_time = 0;
  avg_speed = 0;
  trip_obd_inj_dur = 0;
  trip_obd_fuel_consumption = 0;
  trip_obd_avg_fuel_consumption = 0;
  total_run = 0;
  total_time = 0;
  total_avg_speed = 0;
  total_obd_inj_dur = 0;
  total_obd_fuel_consumption = 0;
  total_obd_avg_fuel_consumption = 0;
  since_reset_run = 0;
  since_reset_time = 0;
  since_reset_obd_inj_dur = 0;
  since_reset_fuel_consumption = 0;
  since_reset_avg_fuel_consumption = 0;
  since_reset_avg_speed = 0;
#if defined(INJECTOR_ENABLED)
  Injector_Open_Duration = 0;
  INJ_TIME = 0;
  num_injection = 0;
  total_duration_inj = 0;
  current_duration_inj = 0;
  total_consumption_inj = 0;
  current_consumption_inj = 0;
  LPH_INJ = 0;
#endif
  t = millis();
  flagNulSpeed = (getOBDdata(OBD_SPD) == 0);
  Serial.println("Сброшены накопления поездки, периода и общего итога; NVS очищена");
  delay(2000);
}
