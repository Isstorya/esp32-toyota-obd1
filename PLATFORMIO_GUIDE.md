# 🚀 PlatformIO - Быстрый старт

## Проблема решена! ✅

Структура проекта настроена правильно для PlatformIO.

---

## 📁 Правильная структура PlatformIO

```
esp32_toyota_obd/
├── platformio.ini          ← Конфигурация проекта
├── src/                    ← Исходный код (ОБЯЗАТЕЛЬНО!)
│   ├── main.cpp           ← Основной файл (был .ino)
│   ├── config_tft.h       ← Настройки
│   ├── display_tft.h      ← Экраны TFT
│   ├── obd_decoder.h      ← Декодер OBD
│   └── storage.h          ← Хранение данных
└── [другие файлы .md]
```

---

## 🔧 Запуск через PlatformIO

### Вариант 1: VS Code (рекомендуется)

1. **Открыть проект:**
   ```
   Файл → Открыть папку → esp32_toyota_obd
   ```

2. **Выбрать окружение:**
   ```
   Внизу на панели PlatformIO:
   Нажать "Default (esp32dev_tft)" или выбрать из списка
   ```

3. **Собрать проект:**
   ```
   Нажать кнопку ✓ (Build)
   или
   Ctrl+Alt+B
   ```

4. **Загрузить в ESP32:**
   ```
   Нажать кнопку → (Upload)
   или
   Ctrl+Alt+U
   ```

### Вариант 2: Командная строка

```bash
# Перейти в папку проекта
cd D:\Projects\toyota-obd-1\esp32_toyota_obd

# Собрать проект
pio run -e esp32dev_tft

# Загрузить в ESP32
pio run -e esp32dev_tft -t upload

# Открыть Serial Monitor
pio device monitor -b 115200
```

---

## 🎯 Доступные окружения (environments)

В `platformio.ini` определены 2 окружения:

### 1. esp32dev_tft (TFT версия) ⭐
```bash
pio run -e esp32dev_tft
```
- Дисплей: TFT ST7735 128x160
- SD карта: Включена
- Библиотека: TFT_eSPI

### 2. esp32dev_oled (OLED версия)
```bash
pio run -e esp32dev_oled
```
- Дисплей: OLED SSD1306 128x64
- SD карта: Опционально
- Библиотека: U8g2

**По умолчанию:** используется `esp32dev_tft`

---

## ⚙️ Настройка platformio.ini

### Текущие настройки TFT:

```ini
[env:esp32dev_tft]
platform = espressif32
board = esp32dev
framework = arduino

upload_speed = 921600        # Скорость загрузки
monitor_speed = 115200       # Скорость Serial Monitor

lib_deps = 
    bodmer/TFT_eSPI@^2.5.43 # Библиотека TFT

build_flags = 
    -D USER_SETUP_LOADED=1   # Настройки TFT через флаги
    -D ST7735_DRIVER=1       # Драйвер ST7735
    -D TFT_WIDTH=128
    -D TFT_HEIGHT=160
    -D TFT_MOSI=23           # Пины SPI
    -D TFT_SCLK=18
    -D TFT_CS=15
    -D TFT_DC=2
    -D TFT_RST=4
    -D SPI_FREQUENCY=40000000 # 40 MHz
    -D SDCARD_ENABLED=1      # SD карта включена
```

### Опциональные функции:

Раскомментируйте в `platformio.ini`:

```ini
build_flags = 
    ...
    -D INJECTOR_ENABLED      # Чтение форсунок
    -D LOGGING_FULL          # Полные логи
    -D DEBUG_OUTPUT=true     # Отладка
```

---

## 📊 Процесс сборки

### Что происходит:

```
1. PlatformIO скачивает платформу ESP32
2. Устанавливает библиотеки (TFT_eSPI)
3. Компилирует src/main.cpp + все .h файлы
4. Создает прошивку .bin
5. Загружает в ESP32 через USB
```

### Типичный вывод успешной сборки:

```
Processing esp32dev_tft (platform: espressif32; board: esp32dev; framework: arduino)
--------------------------------------------------------------------------------
Verbose mode can be enabled via `-v, --verbose` option
CONFIGURATION: https://docs.platformio.org/page/boards/espressif32/esp32dev.html
PLATFORM: Espressif 32 (6.12.0) > Espressif ESP32 Dev Module
HARDWARE: ESP32 240MHz, 320KB RAM, 4MB Flash
Library Manager: Installing bodmer/TFT_eSPI @ ^2.5.43
...
Compiling .pio\build\esp32dev_tft\src\main.cpp.o
Linking .pio\build\esp32dev_tft\firmware.elf
Building .pio\build\esp32dev_tft\firmware.bin
RAM:   [==        ]  18.2% (used 59648 bytes from 327680 bytes)
Flash: [====      ]  42.3% (used 554857 bytes from 1310720 bytes)
======== [SUCCESS] Took 15.23 seconds ========
```

---

## 🐛 Troubleshooting PlatformIO

### Ошибка: "Nothing to build. Please put your source code files to 'src' folder"

✅ **РЕШЕНО!** Файлы теперь в папке `src/`

### Ошибка: "TFT_eSPI.h: No such file or directory"

```bash
# Установить библиотеку вручную:
pio lib install "bodmer/TFT_eSPI@^2.5.43"
```

### Ошибка: "config_tft.h: No such file or directory"

```bash
# Убедиться что все .h файлы в src/:
ls src/
# Должно быть:
# main.cpp
# config_tft.h
# display_tft.h
# obd_decoder.h
# storage.h
```

### Ошибка компиляции в display_tft.h

Проверьте что в `main.cpp` есть:
```cpp
#include <Arduino.h>  // В начале файла!
```

### ESP32 не определяется

```bash
# Проверить порты:
pio device list

# Указать порт явно:
pio run -e esp32dev_tft -t upload --upload-port COM3
```

### Медленная сборка

```bash
# Очистить кэш:
pio run -t clean

# Пересобрать:
pio run
```

---

## 🔄 Переключение между OLED и TFT

### Для TFT версии:

```bash
pio run -e esp32dev_tft -t upload
```

### Для OLED версии:

1. **Создать src для OLED:**
   ```bash
   # Скопировать файлы OLED версии в src/
   copy esp32_toyota_obd.ino src\main.cpp
   copy config.h src\
   copy display.h src\
   ```

2. **Собрать:**
   ```bash
   pio run -e esp32dev_oled -t upload
   ```

---

## 📝 Полезные команды PlatformIO

```bash
# Список всех окружений
pio run --list-targets

# Собрать без загрузки
pio run -e esp32dev_tft

# Загрузить готовую прошивку
pio run -e esp32dev_tft -t upload

# Serial Monitor
pio device monitor

# Очистка
pio run -t clean

# Обновить библиотеки
pio lib update

# Информация о плате
pio boards esp32dev

# Установить конкретную библиотеку
pio lib install "bodmer/TFT_eSPI@2.5.43"
```

---

## 🎨 Настройка TFT через platformio.ini

Преимущество PlatformIO - **не нужно редактировать User_Setup.h**!

Все настройки через build_flags:

```ini
build_flags = 
    # Драйвер
    -D ST7735_DRIVER=1
    -D ST7735_REDTAB        # или GREENTAB160x80, BLACKTAB
    
    # Размер
    -D TFT_WIDTH=128
    -D TFT_HEIGHT=160
    
    # Пины
    -D TFT_MOSI=23
    -D TFT_SCLK=18
    -D TFT_CS=15
    -D TFT_DC=2
    -D TFT_RST=4
    
    # Скорость SPI
    -D SPI_FREQUENCY=40000000  # 40 MHz (можно до 80000000)
    
    # Инверсия цветов (если нужно)
    -D TFT_INVERSION_ON
    
    # Цветовой порядок (если цвета неправильные)
    -D TFT_RGB_ORDER=TFT_BGR  # или TFT_RGB
```

---

## ✅ Готово к сборке!

Теперь можно собирать проект:

### В VS Code:
1. Открыть папку `esp32_toyota_obd`
2. Внизу нажать ✓ (Build)
3. Подключить ESP32
4. Нажать → (Upload)

### В командной строке:
```bash
cd D:\Projects\toyota-obd-1\esp32_toyota_obd
pio run -e esp32dev_tft -t upload
```

**После загрузки:**
```bash
pio device monitor -b 115200
```

Вы увидите:
```
Toyota OBD1 Scanner TFT Edition
Инициализация...
SD карта инициализирована
Инициализация завершена
```

---

## 🎉 Успешной сборки!

**Следующий шаг:** Подключите TFT дисплей и тестируйте!

См. `TFT_QUICKSTART.md` для подключения к автомобилю.

---

**Создано:** 2026-11-04  
**Версия:** PlatformIO Edition
