// Конфигурация для Toyota OBD1 Scanner ESP32
// Настройки под Toyota Vista SV30 1993

#ifndef CONFIG_H
#define CONFIG_H

// ============ НАСТРОЙКИ ДВИГАТЕЛЯ ============
#define Ncyl 6.0              // Количество цилиндров (для Vista SV30 - V6)
#define Ninjection 1          // Впрыск 1 раз за цикл
#define Ls 0.003965888        // Производительность форсунки (л/с), базовый 0.004 или 240cc

// ============ ПИНЫ ESP32 ============
// OBD интерфейс
#define ENGINE_DATA_PIN 19    // GPIO19 - линия VF1 от диагностического разъема
                              // ОБЯЗАТЕЛЬНО через оптопару: 4N35, PC817, TLP521, TLP627(P627)
                              // Рекомендуемые резисторы:
                              //   - Для 4N35/PC817: R_LED=470Ω, R_PULL=10kΩ
                              //   - Для TLP627(P627): R_LED=820Ω, R_PULL=10kΩ (из-за высокого CTR)
#define LED_PIN 2             // GPIO2 - встроенный LED ESP32

// Кнопка управления
#define BUTTON_PIN 18         // GPIO18 - кнопка переключения экранов

// I2C дисплей (SSD1306 128x64)
#define I2C_SDA 21           // GPIO21 - SDA
#define I2C_SCL 22           // GPIO22 - SCL

// Опционально: чтение сигнала с форсунок
#define INJECTOR_PIN 23      // GPIO23 - сигнал с форсунок

// Опционально: SD карта
#define SD_MISO 19           // GPIO19
#define SD_MOSI 23           // GPIO23
#define SD_SCK  18           // GPIO18
#define SD_CS   5            // GPIO5

// ============ ФУНКЦИОНАЛЬНОСТЬ ============
// Раскомментируйте для включения функций:
//#define INJECTOR_ENABLED    // Чтение сигнала с форсунок (менее точно, чем OBD)
//#define SDCARD_ENABLED      // Запись логов на SD карту
//#define LOGGING_FULL        // Полное логирование всех параметров

// ============ OBD ПРОТОКОЛ ============
#define MY_HIGH  HIGH         // Для инвертированной линии используйте LOW
#define MY_LOW   LOW          // Для инвертированной линии используйте HIGH
#define TOYOTA_MAX_BYTES 24   // Максимум байт в пакете OBD

// Индексы параметров OBD
#define OBD_INJ     1         // Время впрыска форсунок (INJ)
#define OBD_IGN     2         // Угол опережения зажигания (IGN)
#define OBD_IAC     3         // Клапан холостого хода (IAC)
#define OBD_RPM     4         // Обороты двигателя (RPM)
#define OBD_MAP     5         // Расходомер воздуха (MAP/MAF)
#define OBD_ECT     6         // Температура двигателя (ECT)
#define OBD_TPS     7         // Положение дроссельной заслонки (TPS)
#define OBD_SPD     8         // Скорость автомобиля (SPD)
#define OBD_OXSENS  9         // Лямбда-зонд

// Битовые флаги (байты 11-14)
#define OBD_FLAG_ASE        11  // Переобогащение после запуска
#define OBD_FLAG_COLD       12  // Холодный двигатель
#define OBD_FLAG_KNOCK      13  // Детонация
#define OBD_FLAG_O2_LOOP    14  // Обратная связь по лямбде
#define OBD_FLAG_ENRICH     15  // Дополнительное обогащение
#define OBD_FLAG_STARTER    16  // Стартер
#define OBD_FLAG_IDLE       17  // Холостой ход (дроссель закрыт)
#define OBD_FLAG_AC         18  // Кондиционер
#define OBD_FLAG_NEUTRAL    19  // Нейтраль
#define OBD_FLAG_MIXTURE1   20  // Смесь первой половины (1-богатая, 0-бедная)
#define OBD_FLAG_MIXTURE2   21  // Смесь второй половины (1-богатая, 0-бедная)

// ============ НАСТРОЙКИ SD КАРТЫ ============
#if defined(SDCARD_ENABLED)
#define FILE_BASE_NAME "Data" // Префикс имени файла
#endif

// ============ DEBUG ============
#define DEBUG_OUTPUT true     // Вывод отладочной информации в Serial

#endif // CONFIG_H
