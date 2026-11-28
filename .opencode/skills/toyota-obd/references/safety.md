# Safety

## Electrical

- `VF1` is about 12 V. It must go through an optocoupler (P627/TLP627,
  4N35, PC817, TLP521) before any ESP32 pin.
- Never connect 12 V to `3.3V`, `5V`, or a GPIO.
- TFT and SD are 3.3 V devices. Check module regulators before applying 5 V.
- ESP32, TFT, SD and the DC-DC converter need a common ground.
- Use a fuse (0.5–1 A) on the car `+B` feed.
- Keep the optocoupler output wire short; `VF1` is sensitive to noise.

## Automotive

- Work with the ignition on but the engine off unless a test explicitly needs
  the engine running.
- Do not flash or rewire while the car is moving.
- `TE1` and `TE2` must be connected to `E1` for the diagnostic stream.
- Verify the DC-DC output voltage before connecting the ESP32.
- If the ECU or wiring is unknown, stop and ask the user.

## Data and firmware

- Long-press reset archives `SINCE_RESET.CSV` and `CURRENT_TRIP.CSV` before
  clearing NVS. Do not reorder this.
- Power off before removing the SD card.
- NVS writes wear flash; do not increase the save frequency without reason.
- Keep CSV headers and NVS keys compatible or provide a migration.
- Do not erase user data or `ALLTIME.CSV` as part of a test.

## Repository

- `legacy/` and `docs/archive/` are historical; do not rewrite them for
  current behavior.
- Do not commit secrets, real Wi-Fi passwords, COM ports or home paths.
- Do not change the license: the project is GPL-3.0 and derives from
  `legacy/`.
- Do not add dependencies without checking flash/RAM impact and asking the
  user.
