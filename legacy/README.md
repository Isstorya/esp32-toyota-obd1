# Legacy / исторические материалы

В этой папке собрано всё, что не участвует в текущей сборке, но важно для
истории проекта.

## Содержимое

| Путь | Что это |
|---|---|
| [`README-ORIGINAL.md`](README-ORIGINAL.md) | Исходное описание проекта TOBD1 |
| [`toyota-obd-1.ino`](toyota-obd-1.ino), [`OBD.ino`](OBD.ino), [`UI.ino`](UI.ino), [`SDCARD.ino`](SDCARD.ino), [`INJECTOR.ino`](INJECTOR.ino), [`EEPROM.ino`](EEPROM.ino) | Оригинальная прошивка для Arduino Uno/Nano |
| [`DEFINES.h`](DEFINES.h) | Настройки оригинальной прошивки |
| [`esp32-oled/`](esp32-oled/) | Старый порт на ESP32 с OLED SSD1306 |
| [`README_ESP32.md`](README_ESP32.md) | Описание порта на ESP32 с OLED |
| [`TOBD1.fzz`](TOBD1.fzz) | Проект платы Fritzing |
| [`TOBD1_схема.jpg`](TOBD1_схема.jpg) | Схема/монтаж |
| [`Data10.csv`](Data10.csv) | Пример записи данных |
| `*.png`, `link.jpg` | Иллюстрации и осциллограммы |
| [`LICENSE`](LICENSE) | Полный текст GNU GPL v3 |

## Что здесь не собирается

Эти файлы не входят в PlatformIO-сборку. Для актуальной прошивки используйте
[`src/`](../src/) и [`platformio.ini`](../platformio.ini).

## Лицензия

Оригинальный проект распространяется по GNU General Public License v3. Текст
лицензии лежит в [`LICENSE`](LICENSE) и в корне репозитория.

## Благодарности

- **talofer99** и **GadgetFreak** — базовая реализация чтения OBD1.
- **Chem407**, **БелыйГусь** и участники
  [carina-e.ru](http://www.carina-e.ru/) и
  [corona-club.ru](https://corona-club.ru/) — расшифровка протокола.
