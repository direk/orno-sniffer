# Validation — 2026-12-17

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
