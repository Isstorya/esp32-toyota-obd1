# Project facts

## Stack

- ESP32 DevKit V1, 240 MHz, 320 KB RAM, 4 MB flash.
- PlatformIO, Arduino framework, environment `esp32dev_tft`.
- TFT_eSPI 2.5.x configured by `build_flags` in `platformio.ini`.
- Arduino `setup()` + `loop()`, hardware interrupts, no ESP-IDF tasks.

## Repository map

| Path | Role |
|---|---|
| `src/main.cpp` | boot, OBD ISR, button, trip math, SD logs, NVS |
| `src/config_tft.h` | pins, `Ncyl`, `Ninjection`, `Ls`, Wi-Fi, feature flags |
| `src/display_tft.h` | eight TFT screens on a sprite, RPM graph, period and diagnostics |
| `src/obd_decoder.h` / `.cpp` | `getOBDdata()`/`decodeObdValue()` formulas and flags |
| `src/storage.h` | `ReadPreferences()` / `SavePreferences()` |
| `src/web_ui.h` | embedded HTML and `GET /api/live` |
| `platformio.ini` | TFT driver, pins, SD flag, upload/monitor speed |
| `docs/` | current user and developer documentation |
| `docs/archive/` | old OLED and Arduino-IDE TFT guides |
| `legacy/` | original Arduino project and old ESP32 OLED port |
| `tools/tft-test/` | standalone display test sketch |

## Runtime flow

```
setup()
  Serial, NVS, TFT, Wi-Fi AP, pins, ISRs, optional SD
loop()
  webUiHandleClient()
  button state machine (single / double / long)
  if (takeObdSnapshot()):
      compute trip, total, since-reset values from obdSnapshot
      update LPH / LPK
      drawScreenSelector()
  redraw every 500 ms even without new packets
  save NVS periodically and when speed returns to zero
  log CSV about once per second while packets arrive
```

## Pins

| GPIO | Function |
|---|---|
| 26 | OBD `VF1` via optocoupler |
| 27 | button to GND |
| 33 | optional indicator LED |
| 23 | TFT/SD MOSI |
| 18 | TFT/SD SCK |
| 19 | TFT/SD MISO |
| 15 | TFT CS |
| 2 | TFT DC |
| 4 | TFT RST |
| 32 | TFT backlight |
| 5 | SD CS |
| 25 | optional injector input |

TFT and SD share SPI. `GPIO19` is MISO, so OBD moved from 19 to 26.

## OBD protocol

- Physical line `VF1`, about 12 V, opto-isolated.
- About 8 ms per bit in the current decoder.
- 4-bit ID, then bytes of 1 start + 8 data + 2 stop bits.
- `ToyotaData[]` is filled by `obdChangeState()`.
- Formulas live in `src/obd_decoder.h`; protocol notes in `docs/protocol.md`.
- `MY_HIGH` / `MY_LOW` in `config_tft.h` select line polarity.

## Storage

NVS namespace `toyota-obd`:

| Key | Meaning |
|---|---|
| `total_run` | all-time distance, km |
| `total_time` | all-time engine time, ms |
| `obd_inj_dur` | all-time injector duration |
| `session_run` | distance since reset, km |
| `session_time` | time since reset, ms |
| `session_inj` | injector duration since reset |
| `inj_dur`, `inj_cons` | optional injector totals |

SD files: `ALLTIME.CSV`, `SINCE_RESET.CSV`, `CURRENT_TRIP.CSV`; archives use
`TRIP_XXXX.CSV` and `RESET_XXXX.CSV`.

## Web API

- AP SSID `Toyota-OBD`, default password `obdscanner`, channel 6.
- `GET /` — embedded HTML.
- `GET /api/live` — JSON with `connected`, `age`, `rpm`, `speed`, `ect`,
  `tps`, `inj`, `ign`, `iac`, `map`, `o2`, `lph`, `lpk`, `avg`, `trip`.
- `connected` means a packet arrived within the last 3 seconds.
- No authentication; this is a local diagnostic AP, not an internet service.

## Feature flags

- `DEMO_MODE` — synthetic data, OBD and SD disabled.
- `INJECTOR_ENABLED` — optional injector input on GPIO25.
- `SDCARD_ENABLED` — enabled by `platformio.ini`, not by `config_tft.h`.
- `LOGGING_FULL` — optional extended logging.

## Known constraints

- No OBD2, no DTC read/clear.
- OBD frame timing is handled in an ISR with `millis()`.
- Shared SPI and limited RAM: avoid large buffers and blocking work.
- TFT is 128×160 portrait; keep drawing coordinates inside 0..127 / 0..159.
- Wi-Fi AP and display both consume RAM; measure before adding features.
