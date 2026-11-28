# Toyota OBD1 Scanner на ESP32

[![Build](https://github.com/Isstorya/esp32-toyota-obd1/actions/workflows/build.yml/badge.svg)](https://github.com/Isstorya/esp32-toyota-obd1/actions/workflows/build.yml)
[![PlatformIO](https://img.shields.io/badge/platform-PlatformIO-orange)](https://platformio.org/)
[![ESP32](https://img.shields.io/badge/board-ESP32-blue)](https://www.espressif.com/en/products/socs/esp32)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-green)](LICENSE)

Диагностический сканер для автомобилей Toyota с протоколом **OBD1 (1988–1996)**
на базе ESP32. Устройство читает поток данных с линии `VF1` диагностического
разъёма, считает расход топлива и пробег, показывает параметры на цветном
TFT-дисплее, пишет журналы на SD-карту и отдаёт живые данные в веб-панель
телефона по Wi-Fi.

Проект проверен на **Toyota Vista SV30 (1993, V6 3.0)**. Должен работать на
большинстве Toyota тех лет: Camry V30, Carina E, Corona, Corolla и др.

> [!WARNING]
> Линия `VF1` использует уровни около 12 В. Подключайте её к ESP32 **только
> через оптопару**. Прямое подключение выведет плату из строя. Неправильная
> схема может повредить ECU автомобиля.

## Возможности

- Чтение параметров OBD1 в реальном времени: RPM, скорость, температура ОЖ,
  TPS, время впрыска, УОЗ, IAC, расход воздуха, лямбда-зонд.
- Расчёт мгновенного и среднего расхода топлива, пробега, времени работы и
  средней скорости.
- Энергонезависимое хранение статистики в NVS (`Preferences`) ESP32.
- 8 цветных экранов на TFT ST7735 128×160, включая график RPM,
  статистику с последнего сброса и диагностику OBD.
- Автоматическая запись трёх CSV-журналов на SD-карту.
- Локальная Wi-Fi точка доступа и адаптивная веб-панель для телефона:
  параметры ECU, период, диагностика и здоровье ESP32.
- Демо-режим: проверка интерфейса и веб-панели без автомобиля.
- Опциональное чтение сигнала форсунки и полное логирование.

## Железо

| Компонент | Назначение |
|---|---|
| ESP32 DevKit V1 (30 пинов) | Контроллер |
| TFT ST7735 128×160 со слотом microSD | Дисплей и логирование |
| Оптопара P627/TLP627 (или 4N35/PC817) | Гальваническая развязка линии VF1 |
| Резисторы 820 Ом и 10 кОм | Для P627 (для 4N35 — 470 Ом и 10 кОм) |
| Кнопка с замыканием на GND | Управление экранами и сбросом |
| microSD 1–32 ГБ, FAT32 | Журналы поездок |
| Провода, макетная плата или PCB | Монтаж |

Подробный список покупок — в [docs/hardware.md](docs/hardware.md).

## Распиновка

| ESP32 | Подключение |
|---|---|
| `GPIO26` | `VF1` через оптопару (выход оптопары) |
| `GPIO27` | Кнопка управления, второй контакт на `GND` |
| `GPIO23` | TFT `SDA`/`MOSI`, SD `MOSI` |
| `GPIO18` | TFT `SCL`/`SCK`, SD `SCK` |
| `GPIO19` | TFT/SD `MISO` |
| `GPIO15` | TFT `CS` |
| `GPIO2` | TFT `DC` |
| `GPIO4` | TFT `RES` |
| `GPIO32` | TFT `BL` (подсветка, можно на 3.3 В) |
| `GPIO5` | SD `CS` |
| `GPIO33` | Индикаторный светодиод (опционально) |
| `GPIO25` | Сигнал форсунки (опционально) |
| `3.3V` / `GND` | Питание TFT, SD и оптопары |

`GPIO19` занят линией MISO, поэтому OBD перенесён на `GPIO26`.
Полная схема, включая оптопару и диагностический разъём, —
в [docs/wiring.md](docs/wiring.md).

## Быстрый старт

1. Установите [VS Code](https://code.visualstudio.com/) и расширение
   **PlatformIO IDE**.
2. Откройте папку проекта. Конфигурация окружения берётся из `platformio.ini`.
3. Соберите и прошейте:

   ```bash
   pio run -e esp32dev_tft
   pio run -e esp32dev_tft -t upload
   pio device monitor -b 115200
   ```

   Проверки для разработки:

   ```bash
   pio test -e native                 # тесты декодера
   pio run -e esp32dev_tft_demo       # DEMO_MODE
   pio run -e esp32dev_tft_injector   # INJECTOR_ENABLED
   ```

4. Подключите ESP32 к автомобилю, замкните `E1 + TE1 + TE2` в диагностическом
   разъёме и включите зажигание.
5. После загрузки подключитесь к Wi-Fi сети `Toyota-OBD` (пароль
   `obdscanner`) и откройте `http://192.168.4.1`.

Проверить прошивку без автомобиля можно в демо-режиме: раскомментируйте
`#define DEMO_MODE` в [`src/config_tft.h`](src/config_tft.h) и пересоберите
проект. Подробности — в [docs/quickstart.md](docs/quickstart.md).

## Настройка

Все параметры собраны в [`src/config_tft.h`](src/config_tft.h):

- `Ncyl` — число цилиндров;
- `Ls` — производительность форсунки, л/с (калибруется по реальному расходу);
- `WIFI_AP_SSID` / `WIFI_AP_PASSWORD` — имя и пароль точки доступа;
- `DEMO_MODE` — тестовые данные без OBD и SD;
- `INJECTOR_ENABLED` — чтение сигнала форсунки.

Пины TFT, драйвер ST7735 и включение SD-карты задаются флагами сборки в
[`platformio.ini`](platformio.ini). Редактировать `User_Setup.h` библиотеки
TFT_eSPI не нужно.

## Управление

| Действие | Результат |
|---|---|
| Одно нажатие | Следующий экран (1 → 2 → … → 8 → 1) |
| Двойное нажатие | Принудительно сбросить буферы журналов на SD |
| Удержание 0,5–2 с | Показать прогресс сброса; отпускание отменяет действие |
| Удержание > 2 с | Архивировать журналы, очистить накопления NVS и начать заново |

Экраны: текущая поездка, общая статистика, пробег и скорость, параметры
двигателя, системные флаги, график RPM, период с последнего сброса,
диагностика OBD. В нижней строке статуса — `SD`, `AP`, `ECU` и возраст
последнего пакета. Описание — в [docs/usage.md](docs/usage.md).

## Файлы на SD-карте

| Файл | Содержимое |
|---|---|
| `ALLTIME.CSV` | Сквозной журнал за всё время, не очищается кнопкой |
| `SINCE_RESET.CSV` | Журнал с последнего сброса |
| `CURRENT_TRIP.CSV` | Текущая поездка |
| `TRIP_XXXX.CSV` | Архив предыдущих поездок |
| `RESET_XXXX.CSV` | Архив периодов между сбросами |

Запись идёт примерно раз в секунду, пока ECU передаёт пакеты. Формат
столбцов и правила архивации — в [docs/usage.md](docs/usage.md#sd-карта).

## Структура проекта

```
esp32-toyota-obd/
├── src/                 # Актуальная прошивка (PlatformIO)
│   ├── main.cpp         # Точка входа, OBD-прерывания, SD-логирование
│   ├── config_tft.h     # Настройки автомобиля, пинов и Wi-Fi
│   ├── display_tft.h    # Экраны TFT
│   ├── obd_decoder.h    # Декодирование протокола Toyota OBD1
│   ├── obd_decoder.cpp  # Чистые формулы декодера
│   ├── storage.h        # Preferences/NVS
│   └── web_ui.h         # Wi-Fi панель и HTTP API
├── test/                # Native-тесты декодера
├── docs/                # Актуальная документация
│   └── archive/         # Старые руководства (OLED и Arduino IDE)
├── legacy/              # Исходный Arduino-проект и исторические материалы
├── tools/               # Вспомогательные скетчи (тест TFT)
├── .opencode/           # Агенты и skill для OpenCode
├── AGENTS.md            # Правила работы агентов с проектом
├── platformio.ini       # Сборка esp32dev_tft и флаги TFT_eSPI
├── CHANGELOG.md
└── LICENSE
```

## Документация

- [docs/quickstart.md](docs/quickstart.md) — сборка, прошивка, демо-режим.
- [docs/wiring.md](docs/wiring.md) — подключение TFT, SD, кнопки и оптопары.
- [docs/hardware.md](docs/hardware.md) — список компонентов и питание.
- [docs/usage.md](docs/usage.md) — экраны, кнопка, SD-журналы, веб-панель.
- [docs/protocol.md](docs/protocol.md) — протокол OBD1 и формулы.
- [docs/calibration.md](docs/calibration.md) — калибровка расхода топлива.
- [docs/troubleshooting.md](docs/troubleshooting.md) — типовые проблемы.
- [docs/optocoupler.md](docs/optocoupler.md) — выбор и монтаж оптопары.
- [docs/roadmap.md](docs/roadmap.md) — план развития и приоритеты.
- [docs/archive/](docs/archive/) — исторические руководства.

## Разработка с агентами OpenCode

В проекте есть готовая команда агентов: `orchestrator`, `architect`,
`implementer`, `verifier`, `reviewer`, `debugger` и `documenter`. Общие
правила лежат в [AGENTS.md](AGENTS.md), устройство команды — в
[.opencode/README.md](.opencode/README.md), проектный skill — в
`.opencode/skills/toyota-obd/`.

Агенты знают про PlatformIO/Arduino, TFT_eSPI, SD, Wi-Fi, NVS, ISR и
требуют сборку `pio run -e esp32dev_tft`. Прошивка и работа с железом
выполняются только с разрешения пользователя.

## Совместимость

- ✅ Toyota Vista SV30 1993 (V6 3.0) — основная платформа.
- ✅ Toyota Camry V30, Carina E, Corona, Corolla 1988–1996 с OBD1.
- ❌ Toyota с OBD2 (после 1996) — другой протокол.
- ❌ Автомобили других производителей без адаптации протокола.

## Лицензия и благодарности

Проект распространяется по лицензии **GPL-3.0**, см. [LICENSE](LICENSE).

Огромная благодарность:

- **talofer99** и **GadgetFreak** — оригинальный код чтения OBD1 для Arduino;
- **Chem407**, **БелыйГусь** и участникам форумов
  [carina-e.ru](http://www.carina-e.ru/) и
  [corona-club.ru](https://corona-club.ru/) — расшифровка протокола и формул;
- сообществу Arduino и ESP32.

Исторические материалы и оригинальный Arduino-проект лежат в
[`legacy/`](legacy/).

---

**Удачной диагностики! 🚗📊**
