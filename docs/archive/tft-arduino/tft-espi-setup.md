# Инструкция по настройке TFT_eSPI библиотеки

## Проблема

Библиотека TFT_eSPI требует ручной настройки файла `User_Setup.h` для каждого типа дисплея.

## Решение 1: Редактирование User_Setup.h (рекомендуется)

### Шаг 1: Найти файл User_Setup.h

**Windows:**
```
C:\Users\<ИМЯ>\Documents\Arduino\libraries\TFT_eSPI\User_Setup.h
```

**macOS:**
```
~/Documents/Arduino/libraries/TFT_eSPI/User_Setup.h
```

**Linux:**
```
~/Arduino/libraries/TFT_eSPI/User_Setup.h
```

### Шаг 2: Открыть в текстовом редакторе

Используйте Notepad++, VS Code, или любой текстовый редактор

### Шаг 3: Найти и раскомментировать драйвер

Найдите строку (около строки 30-40):
```cpp
//#define ST7735_DRIVER
```

Уберите `//` чтобы получилось:
```cpp
#define ST7735_DRIVER
```

### Шаг 4: Закомментировать другие драйверы

Убедитесь что все остальные драйверы закомментированы:
```cpp
//#define ILI9341_DRIVER
//#define ILI9163_DRIVER
//#define ST7789_DRIVER
// и т.д.
```

### Шаг 5: Установить размер дисплея

Найдите (около строки 100-120):
```cpp
//#define TFT_WIDTH  128
//#define TFT_HEIGHT 160
```

Раскомментируйте (уберите `//`):
```cpp
#define TFT_WIDTH  128
#define TFT_HEIGHT 160
```

### Шаг 6: Установить пины для ESP32

Найдите секцию ESP32 (около строки 200-250):
```cpp
// For ESP32 Dev board (only tested with ILI9341 display)
// The hardware SPI can be mapped to any pins

#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   15  // Chip select control pin
#define TFT_DC    2  // Data Command control pin
#define TFT_RST   4  // Reset pin (could connect to RST pin)
//#define TFT_RST  -1  // Set TFT_RST to -1 if display RESET is connected to ESP32 board RST
```

### Шаг 7: Установить скорость SPI

Найдите (около строки 400-450):
```cpp
// #define SPI_FREQUENCY  27000000
#define SPI_FREQUENCY  40000000
```

Для ST7735 рекомендуется 40 MHz

### Шаг 8: Сохранить и закрыть

Сохраните файл `User_Setup.h` и закройте редактор

---

## Решение 2: Использование собственного Setup файла

Если не хотите редактировать библиотеку, можно создать отдельный setup:

### Шаг 1: Создать Setup файл

Создайте в папке проекта файл `User_Setup_Custom.h`:

```cpp
// User_Setup_Custom.h для Toyota OBD1 Scanner TFT

#define ST7735_DRIVER

#define TFT_WIDTH  128
#define TFT_HEIGHT 160

// Цветовая схема
#define ST7735_GREENTAB160x80  // Для зеленого таба
// или
#define ST7735_REDTAB          // Для красного таба

// ESP32 пины
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST   4

// Скорость
#define SPI_FREQUENCY  40000000

// Загрузка шрифтов
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
```

### Шаг 2: Изменить User_Setup_Select.h

Откройте `libraries/TFT_eSPI/User_Setup_Select.h` и добавьте в конец:

```cpp
#include <../../../User_Setup_Custom.h>  // Custom setup в папке проекта
```

---

## Решение 3: Через PlatformIO (самое простое)

Если используете PlatformIO, настройки уже в `platformio_tft.ini`:

```ini
build_flags = 
    -D USER_SETUP_LOADED=1
    -D ST7735_DRIVER=1
    -D TFT_WIDTH=128
    -D TFT_HEIGHT=160
    -D TFT_MOSI=23
    -D TFT_SCLK=18
    -D TFT_CS=15
    -D TFT_DC=2
    -D TFT_RST=4
    -D SPI_FREQUENCY=40000000
```

Ничего редактировать не нужно!

---

## Проверка настройки

После настройки загрузите любой пример из TFT_eSPI:

```
Файл → Примеры → TFT_eSPI → 160x128 → TFT_graphicstest_PDQ
```

Если на дисплее появляются цвета и геометрические фигуры - всё настроено правильно!

---

## Типичные проблемы

### 1. Белый / пустой экран

**Причина:** Неправильный драйвер или пины

**Решение:**
- Проверьте что выбран ST7735_DRIVER
- Проверьте пины TFT_CS, TFT_DC, TFT_RST
- Проверьте питание 3.3V

### 2. Перевернутое / смещенное изображение

**Причина:** Неправильный тип ST7735

**Решение:** Попробуйте разные определения в User_Setup.h:
```cpp
#define ST7735_GREENTAB160x80   // Зеленый таб
#define ST7735_REDTAB           // Красный таб
#define ST7735_BLACKTAB         // Черный таб
```

### 3. Неправильные цвета

**Причина:** Неправильная цветовая схема

**Решение:** В User_Setup.h измените:
```cpp
#define TFT_RGB_ORDER TFT_RGB  // или TFT_BGR
```

### 4. Мерцание / медленное обновление

**Причина:** Низкая скорость SPI

**Решение:** Увеличьте SPI_FREQUENCY до 40-80 MHz:
```cpp
#define SPI_FREQUENCY  80000000  // 80 MHz максимум
```

---

## Полный пример User_Setup.h для нашего проекта

```cpp
// TOYOTA OBD1 SCANNER TFT SETUP

// Драйвер дисплея
#define ST7735_DRIVER
#define ST7735_REDTAB  // Или GREENTAB160x80 / BLACKTAB

// Размер
#define TFT_WIDTH  128
#define TFT_HEIGHT 160

// ESP32 пины
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST   4

// Скорость
#define SPI_FREQUENCY  40000000

// Цвета (обычно оставляем по умолчанию)
#define TFT_RGB_ORDER TFT_BGR  // Или TFT_RGB если цвета неправильные

// Шрифты (рекомендуется загрузить все)
#define LOAD_GLCD   // Font 1 (оригинальный Adafruit)
#define LOAD_FONT2  // Small 16 pixel high font
#define LOAD_FONT4  // Medium 26 pixel high font
#define LOAD_FONT6  // Large 48 pixel font
#define LOAD_FONT7  // 7 segment 48 pixel font
#define LOAD_FONT8  // Large 75 pixel font
#define LOAD_GFXFF  // FreeFonts

#define SMOOTH_FONT  // Сглаживание шрифтов (опционально)
```

---

## Быстрая проверка через Serial Monitor

Добавьте в setup():
```cpp
tft.init();
Serial.begin(115200);
Serial.println("TFT initialized");
tft.fillScreen(TFT_RED);
delay(1000);
tft.fillScreen(TFT_GREEN);
delay(1000);
tft.fillScreen(TFT_BLUE);
```

Если дисплей мигает красным, зеленым, синим - всё работает!

---

## Готово!

После настройки библиотеки можете загружать `esp32_toyota_obd_tft.ino`

**Удачи! 🎨**
