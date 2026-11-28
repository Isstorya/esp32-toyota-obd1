# Архив документации

Здесь лежат руководства предыдущих версий проекта. Они сохранены для
истории и могут ссылаться на файлы, которых больше нет в корне репозитория.
Для актуальной сборки используйте [основную документацию](../README.md).

## OLED-версия (Arduino IDE)

[oled/](oled/) — порт на ESP32 с монохромным OLED SSD1306 128×64 на шине I2C.
Это отдельная ветка развития: другой дисплей, другие пины, библиотека U8g2.

| Файл | Содержимое |
|---|---|
| [README.md](oled/README.md) | Полное описание OLED-версии |
| [index.md](oled/index.md) | Стартовая страница проекта |
| [quickstart.md](oled/quickstart.md) | Быстрый старт |
| [wiring.md](oled/wiring.md) | Схема подключения OLED |
| [flash-guide.md](oled/flash-guide.md) | Прошивка через Arduino IDE |
| [shopping-list.md](oled/shopping-list.md) | Список покупок |
| [faq.md](oled/faq.md) | Старый FAQ |
| [changelog-v1.md](oled/changelog-v1.md) | История версии 1.0.0 |

Исходники этой версии перенесены в
[`legacy/esp32-oled/`](../../legacy/esp32-oled/).

## Ранняя TFT-версия (Arduino IDE)

[tft-arduino/](tft-arduino/) — первая реализация с TFT ST7735, ещё без
PlatformIO и веб-панели.

| Файл | Содержимое |
|---|---|
| [README.md](tft-arduino/README.md) | Большое руководство по TFT-версии |
| [quickstart.md](tft-arduino/quickstart.md) | Быстрый старт |
| [tft-espi-setup.md](tft-arduino/tft-espi-setup.md) | Настройка `User_Setup.h` |
| [white-screen-fix.md](tft-arduino/white-screen-fix.md) | Лечение белого экрана |
| [wiring-visual.md](tft-arduino/wiring-visual.md) | Схема в картинках |
| [platformio-guide.md](tft-arduino/platformio-guide.md) | Ранний гайд по PlatformIO |

Часть решений из этих документов актуальна до сих пор, но пути к файлам и
способ сборки устарели.

## Исходный шаблон агентов

[agent-template/](agent-template/) — общий набор `for-opencode-agents` для
ESP32/ESP-IDF. Из него сделана актуальная команда в
[`.opencode/`](../../.opencode/) и [`AGENTS.md`](../../AGENTS.md).

## Почему это в архиве

Актуальная версия живёт в [`src/`](../../src/) и собирается через
[`platformio.ini`](../../platformio.ini). В ней:

- один вход `src/main.cpp` вместо `.ino` в корне;
- TFT_eSPI настраивается флагами сборки, без правки `User_Setup.h`;
- OBD перенесён на `GPIO26`;
- добавлены Wi-Fi панель, демо-режим и журналы на SD.
