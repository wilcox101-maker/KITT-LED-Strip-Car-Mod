# Firmware: KnightRiderFront (rev 5)

Source: [`firmware/KnightRiderFront/`](../firmware/KnightRiderFront/) (PlatformIO project; the `.ino` also builds in
the Arduino IDE). UI preview with a simulated device: [`docs/firmware-ui-preview/`](firmware-ui-preview/index.html).

> [!IMPORTANT]
> **Host-only.** Rev 5 has been checked with `tools/hostcheck/check.sh` (a C++ syntax/type check against API stubs,
> all 9 board configs pass). It has **not** been built with the real toolchains, flashed or bench-tested. The
> 2026-10-15 bench pass in the README predates this firmware.

## What it does

60-LED WS2812B strip: red scanner with a fading tail, amber chase, centre-out red "brake" fill, red hazard blink,
red/blue and red/white show patterns. Control from Serial, BLE, a Wi-Fi web UI (Lights + Network tabs, live LED
bar, settings saved to flash), GPIO mode pins and a speed pot. OTA updates on Wi-Fi boards.

## Vehicle inputs: see SAFETY.md first

The firmware has seven active-LOW inputs (four turn, brake, two mode pins) meant for relay contacts to GND.
Unwired, they read inactive and the bar runs as a stand-alone show bar.
The design intent is that the bar **listens** to the car's turn, brake and hazard circuits through relay or
optocoupler isolation, so it mirrors the car's own lamps and never powers or switches them: follow
[SAFETY.md](../SAFETY.md) §4a for that wiring. Wiring them into a particular car is the owner's decision (AGENTS.md
hard rules); until then, treat them as bench / show-switch inputs.
Never put 5 V or 12 V on any GPIO.

## Boards

| Board | PlatformIO env | Features | DATA / LF LR RF RR / BRK / POL 1st / POT |
|---|---|---|---|
| Pico W, Pico 2 W | `picow`, `pico2w` | Wi-Fi, web, OTA, BLE | 14 / 2 3 4 5 / 6 / 7 8 / 26 |
| Pico, Pico 2 | `pico`, `pico2` | Lights, pot, Serial | same |
| ESP32 DevKitC | `esp32` | Wi-Fi, web, OTA, BLE | 13 / 18 19 21 22 / 23 / 32 33 / 34 |
| ESP32-S3 DevKitC-1 | `esp32s3` | Wi-Fi, web, OTA, BLE | 18 / 4 5 6 7 / 15 / 16 17 / 1 |
| ESP32-C3 DevKitM-1 | `esp32c3` | Wi-Fi, web, OTA, BLE | 10 / 1 3 4 5 / 6 / 7 20 / 0 |
| ESP32-C6 DevKitC-1 | `esp32c6` | Wi-Fi, web, OTA, BLE | 21 / 1 2 3 10 / 11 / 18 19 / 0 |
| ESP32-S2 | `esp32s2` | Wi-Fi, web, OTA (no BT) | 16 / 5 6 7 8 / 9 / 10 11 / 1 |

Defaults avoid strapping, flash/PSRAM and native-USB pins; the ESP32 pot is on ADC1 (ADC2 fails with Wi-Fi on).
Override any pin with a build flag, e.g. `-DPIN_DATA=12`. Check against the exact board's pinout before wiring.

## Toolchain assumptions (verify on first build)

- FastLED 3.9+.
- Pico: Earle Philhower arduino-pico, current release; BLE uses the core's own `BLE` library (not ArduinoBLE);
  Wi-Fi uses `WiFi.beginNoBlock()`. PlatformIO: maxgerhardt `platform-raspberrypi`.
- ESP32: arduino-esp32 3.x via pioarduino; built-in BLE library; partition `min_spiffs.csv` (Wi-Fi + BT + web does
  not fit the default 1.2 MB app).
- Calls not yet confirmed against the real cores: `WiFi.scanNetworks(true)` / `scanComplete()` / `ENC_TYPE_NONE`
  (Pico), and the ESP32 BLE callback signatures on core 3.3's NimBLE backend.

## Commands (Serial, BLE, web `/cmd?c=`)

`mode=N|P|F`, `b=0-255`, `s=10-70`, `status`, `config`, `save`, `defaults`; settings `eye fade trail amb brk haz fl
hold deb pot dead ma`; network (Serial/web only, refused over BLE) `wifi ssid wpass apssid appass host otapass
token netsave reboot`. Reboot is refused while a brake or turn input is active. Full list in the sketch header.

## History (this design chat, 2026-11-16 to 2026-11-17)

- **Rev 1** (the owner's original): review found the brake pin didn't override Police/First Responder, flasher
  off-phases dropped back to the scanner, the pot overwrote remote speed, the trail never showed, Serial blocked,
  Wi-Fi blocked boot, and the 5 V input wiring note would damage the MCU.
- **Rev 2:** all review fixes; inputs changed to relay contact to GND with pull-ups (owner: "Relay interface to
  vehicle").
- **Rev 3:** live LED bar and a settings panel in the web UI; settings saved to flash.
- **Rev 4:** Network tab (status, scan, Wi-Fi/AP/hostname/OTA/API-key settings, protected reboot).
- **Rev 5:** one source for Pico W / Pico 2 W / Pico / Pico 2 and ESP32 / S2 / S3 / C3 / C6; Pico BLE moved from
  ArduinoBLE (unsupported on arduino-pico) to the core's `BLE` library.
