---
name: Toyota OBD1 ESP32
description: "Use when working on this Toyota OBD1 ESP32 scanner: PlatformIO/Arduino firmware, TFT_eSPI UI, SD CSV logs, Wi-Fi web panel, NVS storage, OBD1 interrupts, wiring, and docs."
---

# Toyota OBD1 ESP32 — skill

## When to use

Load this skill before any work on:

- `src/` firmware: OBD decoding, ISRs, TFT screens, SD logging, NVS, web UI;
- `platformio.ini` and the `esp32dev_tft` build;
- wiring, optocoupler, TFT/SD pin conflicts, power;
- documentation, calibration, troubleshooting, release notes;
- review or debugging of this repository.

## Core rules

1. Read `AGENTS.md` and the relevant files before proposing changes.
2. The framework is **Arduino via PlatformIO**, not ESP-IDF and not a
   FreeRTOS task application. Do not introduce tasks, queues or `app_main`
   unless the user explicitly asks and the plan justifies it.
3. Build with `pio run -e esp32dev_tft` before claiming success.
4. Never perform upload, serial monitor, power or car actions without explicit
   user approval.
5. Keep `VF1` isolated: about 12 V must never reach a GPIO directly.
6. Preserve `legacy/` and `docs/archive/`; they are history, not build inputs.
7. Keep CSV headers, NVS keys and `/api/live` JSON fields backward compatible.
8. Update `docs/` and `CHANGELOG.md` when behavior, pins, API or build changes.

## References

- `references/project-facts.md` — files, pins, runtime flow, storage, API.
- `references/validation.md` — commands, evidence rules, hardware gate.
- `references/safety.md` — electrical, automotive, data and license safety.

## Verification checklist

- [ ] Read `AGENTS.md` and the affected source/docs.
- [ ] Checked pin map and shared SPI.
- [ ] Checked ISR safety (`volatile`, no blocking calls).
- [ ] Checked NVS keys, CSV header, JSON field compatibility.
- [ ] Ran `pio run -e esp32dev_tft`, or stated `NOT RUN` with a reason.
- [ ] Did not claim hardware behavior without a log or user confirmation.
- [ ] Updated docs/changelog if needed.
- [ ] No secrets, local paths or build artifacts added.
