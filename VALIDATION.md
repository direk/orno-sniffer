# Validation

## LED heartbeat — 2026-12-18

- Added a GPIO2 active-low output with a 100 ms pulse every 2 seconds using
  ESPHome interval actions and a non-blocking delay.
- Full ESP8266 `esp12e` firmware build on ESPHome 2026.12.1: passed.
- Actual onboard LED pin/polarity and blinking have not been verified on hardware.

## YAML GPIO configuration — 2026-12-18

- Added `data_pin` and `clock_pin` under the sensor configuration. Defaults
  remain GPIO5/GPIO4 for compatibility with existing YAML files.
- Ten ESPHome configuration cases passed: defaults, custom GPIO12/GPIO14,
  duplicate pins, GPIO16 on either input, flash GPIO6/GPIO9, negative pin,
  analog-only pin and an attempted output-mode pin configuration.
- Full ESP8266 firmware build on ESPHome 2026.12.1 passed with custom
  GPIO12/GPIO14. Generated code sets both requested pins; ISR masks are
  computed outside the interrupt handler and both pins remain passive inputs.
- RAM: 29,212 / 81,920 bytes; flash: 370,484 / 1,044,464 bytes.
- Used temporary placeholder secrets; no device was flashed or tested.

## ESPHome 2026.12.1 compatibility — 2026-12-18

- Replaced the version-dependent `format_hex_pretty` call with a fixed
  72-byte stack buffer for the 24-byte frame tail.
- Full ESP8266 firmware compilation with ESPHome 2026.12.1 and board `esp12e`:
  passed, including C++ compilation, linking, and firmware BIN generation.
  Used the local component under test and placeholder Wi-Fi/OTA secrets plus
  a temporary random API key; no device was flashed.
- RAM: 29,204 / 81,920 bytes; flash: 370,404 / 1,044,464 bytes.
- Native synthetic protocol tests: passed with C++17 and warnings as errors.
- Added `refresh: 0s` to the example so GitHub fixes are fetched on each build.
- Hardware validation has not been performed.

## Validation — 2026-12-17

## Native Home Assistant API

- Replaced MQTT with the native encrypted ESPHome API; removed MQTT sensor
  options and MQTT credentials from the example secrets file.
- ESPHome 2025.9.3 configuration validation and C++ source generation: passed
  using the GitHub component source and a temporary random API key.
- Generated source contains the native API server and no MQTT client.
- Full firmware compilation and hardware validation: not performed.

## GitHub source update

- GitHub source validation: passed. An isolated copy of `orno.yaml` with
  placeholder secrets cloned `https://github.com/direk/orno-sniffer`, branch
  `main`, and loaded `components/orno_sniffer` without a local components folder.
- ESPHome 2025.9.3 C++ source generation from that GitHub source: passed.
- Native C++ synthetic protocol tests rerun locally: passed with
  `-std=c++17 -Wall -Wextra -Werror`.
- A full firmware build and hardware tests were not run during the GitHub
  source update. The earlier validation results below remain historical.

## Earlier package validation

- ESPHome 2025.9.3 configuration validation: passed using placeholder secrets.
- ESPHome C++ source generation: passed, including the external component
  configuration and copying its C++ headers into the generated project.
- Native C++ synthetic protocol tests: passed with `-std=c++17 -Wall
  -Wextra -Werror` (see README for the exact command).
- Full ESP8266 firmware build: not completed. The required
  `platformio/espressif8266@4.2.1` package was unavailable locally and DNS
  resolution for `api.registry.platformio.org` was blocked in the execution
  environment. No firmware binary is supplied.
- Hardware validation: not performed; no meter, live bus capture, original
  firmware source or verified OR-WAT-408 register specification was available.
- No device was flashed and no connection to the user's MQTT broker was made.

This is an experimental reconstruction of the linked article's protocol,
not a confirmed working OR-WAT-408 integration. First compile it in an
ESPHome environment with toolchain access, then verify raw frames and
voltage/power readings against the meter display.
