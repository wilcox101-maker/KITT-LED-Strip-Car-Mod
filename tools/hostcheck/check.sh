#!/usr/bin/env bash
# Host-only compile check of firmware/KnightRiderFront against API stubs.
# Catches C++ / #if / type errors for every board config. NOT a real build:
# the stubs only mirror the library calls the sketch uses.
# Usage: tools/hostcheck/check.sh   (needs g++ with C++17)
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; SRC="$HERE/../../firmware/KnightRiderFront/src/KnightRiderFront.ino"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
cfg() { printf '%s\n' "$@" > "$TMP/$NAME.h"; }
NAME=picow;    cfg '#define ARDUINO_ARCH_RP2040 1' '#define PICO_CYW43_SUPPORTED 1' '#define ENABLE_BLUETOOTH 1'
NAME=pico2w;   cfg '#define ARDUINO_ARCH_RP2040 1' '#define PICO_RP2350 1' '#define PICO_CYW43_SUPPORTED 1' '#define ENABLE_BLUETOOTH 1'
NAME=pico;     cfg '#define ARDUINO_ARCH_RP2040 1'
NAME=esp32;    cfg '#define ARDUINO_ARCH_ESP32 1' '#define CONFIG_IDF_TARGET "esp32"' '#define CONFIG_IDF_TARGET_ESP32 1' '#define CONFIG_BT_ENABLED 1' '#define CONFIG_BLUEDROID_ENABLED 1'
NAME=esp32s3;  cfg '#define ARDUINO_ARCH_ESP32 1' '#define CONFIG_IDF_TARGET "esp32s3"' '#define CONFIG_IDF_TARGET_ESP32S3 1' '#define CONFIG_BT_ENABLED 1' '#define CONFIG_BLUEDROID_ENABLED 1'
NAME=esp32c3;  cfg '#define ARDUINO_ARCH_ESP32 1' '#define CONFIG_IDF_TARGET "esp32c3"' '#define CONFIG_IDF_TARGET_ESP32C3 1' '#define CONFIG_BT_ENABLED 1' '#define CONFIG_BLUEDROID_ENABLED 1'
NAME=esp32c6;  cfg '#define ARDUINO_ARCH_ESP32 1' '#define CONFIG_IDF_TARGET "esp32c6"' '#define CONFIG_IDF_TARGET_ESP32C6 1' '#define CONFIG_BT_ENABLED 1' '#define CONFIG_NIMBLE_ENABLED 1'
NAME=esp32s2;  cfg '#define ARDUINO_ARCH_ESP32 1' '#define CONFIG_IDF_TARGET "esp32s2"' '#define CONFIG_IDF_TARGET_ESP32S2 1'
NAME=esp32_noble; cfg '#define ARDUINO_ARCH_ESP32 1' '#define CONFIG_IDF_TARGET "esp32"' '#define CONFIG_IDF_TARGET_ESP32 1' '#define CONFIG_BT_ENABLED 1' '#define CONFIG_BLUEDROID_ENABLED 1' '#define ENABLE_BLE 0'
fail=0
for h in "$TMP"/*.h; do
  n=$(basename "$h" .h)
  if out=$(g++ -std=gnu++17 -fsyntax-only -Wall -Wextra -Wno-unused-function -Wno-unused-variable -Wno-unused-parameter \
            -I"$HERE/stubs" -include "$h" -x c++ "$SRC" 2>&1) && [ -z "$out" ]; then echo "PASS $n"
  else echo "FAIL $n"; echo "$out" | head -20; fail=1; fi
done
exit $fail
