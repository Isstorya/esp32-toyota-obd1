# Документация

Актуальная документация для текущей PlatformIO-прошивки (TFT + SD + Wi-Fi).
Начните с [быстрого старта](quickstart.md), затем перейдите к нужному разделу.

| Документ | О чём |
|---|---|
| [quickstart.md](quickstart.md) | Сборка, прошивка, первый запуск, демо-режим |
| [wiring.md](wiring.md) | Полная схема подключения и диагностический разъём |
| [hardware.md](hardware.md) | Компоненты, питание, ориентировочная стоимость |
| [usage.md](usage.md) | Экраны, кнопка, SD-журналы, Wi-Fi панель |
| [protocol.md](protocol.md) | Toyota OBD1, кадры, формулы, флаги |
| [calibration.md](calibration.md) | Калибровка `Ls` по реальному расходу |
| [troubleshooting.md](troubleshooting.md) | Белый экран, нет OBD, SD, Wi-Fi, перезагрузки |
| [optocoupler.md](optocoupler.md) | P627/TLP627, альтернативы и монтаж |
| [roadmap.md](roadmap.md) | План развития, приоритеты и критерии приёмки |

## Архив

В [archive/](archive/) сохранены предыдущие руководства:

- [archive/oled/](archive/oled/) — ESP32-версия с OLED SSD1306 (Arduino IDE).
- [archive/tft-arduino/](archive/tft-arduino/) — ранняя TFT-версия для Arduino
  IDE с настройкой `User_Setup.h`.

Эти документы оставлены для истории и могут ссылаться на файлы, которых
больше нет в корне репозитория. Для текущей сборки используйте разделы выше.

## Для агентов OpenCode

- [`AGENTS.md`](../AGENTS.md) — правила проекта, пины, сборка и критерии
  доказательств.
- [`.opencode/README.md`](../.opencode/README.md) — состав команды агентов.
- [`.opencode/skills/toyota-obd/`](../.opencode/skills/toyota-obd/) — skill
  с фактами проекта, проверками и техникой безопасности.

## Соглашения

- Прошивка собирается только из `src/` через PlatformIO, окружение
  `esp32dev_tft`.
- Настройки автомобиля и пинов — в [`src/config_tft.h`](../src/config_tft.h).
- Флаги драйвера дисплея и SD-карты — в [`platformio.ini`](../platformio.ini).
- Старый код и материалы находятся в [`legacy/`](../legacy/) и не участвуют
  в сборке.
