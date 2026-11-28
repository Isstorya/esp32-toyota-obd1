// Конфигурация для Toyota OBD1 Scanner ESP32 - TFT версия
// Настройки под Toyota Vista SV30 1993 + TFT 128x160 + SD карта

#ifndef CONFIG_TFT_H
#define CONFIG_TFT_H

// ============ НАСТРОЙКИ ДВИГАТЕЛЯ ============
#define Ncyl 6.0              // Количество цилиндров (для Vista SV30 - V6)
#define Ninjection 1          // Впрыск 1 раз за цикл
#define Ls 0.003965888        // Производительность форсунки (л/с), базовый 0.004 или 240cc

// ============ ПИНЫ ESP32 для TFT + SD ============
// OBD интерфейс - ИЗМЕНЕНО! Был GPIO19, теперь GPIO26
#define ENGINE_DATA_PIN 26    // GPIO26 - линия VF1 (через оптопару!)
#define LED_PIN 33            // GPIO33 - индикатор (не использовать GPIO2: это TFT_DC)

// Кнопка управления
#define BUTTON_PIN 27         // GPIO27 - кнопка переключения экранов

// SPI для TFT дисплея и SD карты (общая шина)
// Эти пины определены в platformio.ini через build_flags
// Не переопределяем их здесь!
// #define TFT_MOSI 23       // Определено в platformio.ini
// #define TFT_SCLK 18       // Определено в platformio.ini
// #define TFT_CS   15       // Определено в platformio.ini
// #define TFT_DC   2        // Определено в platformio.ini
// #define TFT_RST  4        // Определено в platformio.ini

// Дополнительные пины
#define TFT_BL   32          // GPIO32 - Backlight (опционально, можно на 3.3V)

// Локальная Wi-Fi точка доступа для панели телефона
#define WIFI_AP_SSID     "Toyota-OBD"
#define WIFI_AP_PASSWORD "obdscanner" // минимум 8 символов; смените на свой пароль
#define WIFI_AP_CHANNEL  6

// SD карта модуль (та же SPI шина)
#define SD_CS    5           // GPIO5  - Chip Select для SD

// Опционально: чтение сигнала с форсунок
#define INJECTOR_PIN 25      // GPIO25 - сигнал с форсунок

// ============ ДИСПЛЕЙ ============
#define TFT_WIDTH  128        // Ширина дисплея в пикселях
#define TFT_HEIGHT 160        // Высота дисплея в пикселях
#define TFT_ROTATION 0        // Поворот: 0=портрет, 1=ландшафт, 2=портрет перевёрнутый, 3=ландшафт перевёрнутый

// Цвета (RGB565 формат)
#define COLOR_BG       0x0000  // Черный фон
#define COLOR_TEXT     0xFFFF  // Белый текст
#define COLOR_TITLE    0x07FF  // Голубой для заголовков
#define COLOR_VALUE    0x07E0  // Зеленый для значений
#define COLOR_WARN     0xFD20  // Оранжевый для предупреждений
#define COLOR_ERROR    0xF800  // Красный для ошибок
#define COLOR_GRAY     0x7BEF  // Серый для рамок

// ============ ФУНКЦИОНАЛЬНОСТЬ ============
// SDCARD_ENABLED определен в platformio.ini
// Раскомментируйте для дополнительных функций:
//#define DEMO_MODE          // Тестовые данные вместо OBD для проверки интерфейса
//#define INJECTOR_ENABLED    // Чтение сигнала с форсунок (менее точно, чем OBD)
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
#define FILE_BASE_NAME "Data" // Префикс имени файла

// ============ DEBUG ============
#define DEBUG_OUTPUT true     // Вывод отладочной информации в Serial

// ============ ШРИФТЫ ============
// TFT_eSPI использует встроенные шрифты
#define FONT_SMALL   1        // 8px
#define FONT_MEDIUM  2        // 16px
#define FONT_LARGE   4        // 26px
#define FONT_HUGE    6        // 48px (для больших значений)

#endif // CONFIG_TFT_H
