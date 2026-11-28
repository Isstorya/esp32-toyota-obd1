# Validation rules

## Build

```bash
pio run -e esp32dev_tft
pio run -e esp32dev_tft_demo
pio run -e esp32dev_tft_injector
pio test -e native
```

`pio test -e native` требует host-компилятор `gcc/g++`. Если его нет, напиши
`NOT RUN` и причину; CI запускает тест на Ubuntu.

Success criteria:

- exit code 0;
- `SUCCESS` in PlatformIO output;
- no new compiler errors;
- warnings are reported, not hidden.

If PlatformIO is not on `PATH`, use the installed executable and state the
exact command. Do not silently skip the build.

## Static checks

```bash
git status --short
git diff --check
```

For documentation link checks, use the project helper if present:

```bash
python tools/check-links.py
```

Otherwise verify changed links manually.

## Hardware gate

Upload, monitor, power and car tests require explicit user approval. Before
asking, state:

- what will be flashed;
- which port/board is expected;
- what the user must connect or disconnect;
- what could go wrong;
- what log/observation is needed.

Approved examples:

```bash
pio run -e esp32dev_tft -t upload
pio device monitor -b 115200
```

Never run an unbounded monitor. Capture a bounded excerpt and summarize it.

## Evidence table

| Claim | Required evidence |
|---|---|
| Builds | `pio run` SUCCESS output |
| Boots | serial boot log |
| Display works | user observation, photo or serial confirmation |
| SD works | file list and first CSV rows |
| Wi-Fi works | SSID, IP and `/api/live` response |
| OBD works | `ToyotaNumBytes > 0`, plausible values |
| Power stable | no brownout/reset in a stated test window |

Without evidence, report `NOT VERIFIED`.

## Reporting

Every implementation or debugging report must include:

1. what changed or was tested;
2. exact commands run;
3. result (SUCCESS / FAIL / NOT RUN + reason);
4. risks and unverified parts;
5. next manual test steps.
