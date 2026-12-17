# ORNO OR-WAT-408 → ESP8266 → MQTT → Home Assistant

Experimental ESPHome external component for an already-wired, two-signal
meter tap. This recreates the **protocol described in the linked blog post**.
It has not been tested on your OR-WAT-408, and that model number does not
prove which measurement IC/protocol is inside. Matching live frame logs and
comparing measurements with the display are required before relying on it.

## Configure

1. Copy `secrets.yaml.example` to `secrets.yaml` next to `orno.yaml`
   and enter your Wi-Fi, MQTT broker credentials and a new OTA password.
   The YAML downloads `orno_sniffer` from the `main` branch of
   https://github.com/direk/orno-sniffer. ESPHome expects the component at
   `components/orno_sniffer` in that repository.
2. Edit `components/orno_sniffer/pins.h` in that repository and push the change
   before compiling:

   ```cpp
   #define ESP_SDO 5  // replace with your actual data GPIO
   #define ESP_SCK 4  // replace with your actual clock GPIO
   ```

   Defaults are examples, not a recovered pinout. Use GPIO numbers rather
   than board D-labels. GPIO16 cannot provide the required interrupt.
   GPIO6–11 normally connect to flash and are rejected. GPIO0/2/15 affect
   boot mode; GPIO1/3 are UART pins and the boot ROM can still use them.
3. Set `esp8266.board` in `orno.yaml` for the actual ESP module and flash
   capacity. `esp12e` is only an example (4 MB module).
4. Validate and build with ESPHome 2025.9.3 or later:

   ```sh
   esphome config orno.yaml
   esphome compile orno.yaml
   ```

   No device is flashed by either command. Keep a backup of the old firmware
   before replacing it. The old web firmware may require a serial first
   installation; its web updater is not assumed to accept an ESPHome image.
   Once ESPHome is installed, subsequent updates can use ESPHome OTA.

## Electrical precautions

The meter's internal power and signal ground may be at mains potential.
Do not attach USB, serial programmers, grounded test equipment, or touch
exposed circuitry while connected to mains without verified suitable
isolation. For serial flashing, unplug the meter from mains and use an
appropriate programming setup; account for its internal cells and avoid
backfeeding its supply. This software does not establish that existing
wiring, signal voltage or ESP power capacity is safe. ESP8266 inputs are
3.3 V logic. No new wiring or power changes are prescribed here.

## Home Assistant

Configure Home Assistant's **MQTT integration** to use the same broker.
ESPHome publishes retained discovery messages under `homeassistant`.
Voltage and Power should appear under one device. The native ESPHome API
and a device web page are not enabled.

Explicit state topics:

| Topic | Value |
| --- | --- |
| `orno_wat_408/voltage` | Volts |
| `orno_wat_408/power` | Watts |
| `orno_wat_408/status` | ESPHome's online/offline availability |
| `orno_wat_408/debug` | ESPHome log messages, including frame tails |

State messages publish every 5 s while readings are fresh. Invalid or
missing frames lead to NaN/unknown readings, with MQTT `expire_after: 20s`
as an additional guard against stale data. Boot does not publish zero as a
measurement. Device availability describes the MQTT connection, not the
health of the internal meter bus.

## How capture works

Both pins are passive inputs. A short ISR samples data at each logical
clock rising edge and commits the bit on the falling edge, after checking
whether the high pulse was a delimiter. There are no waits inside the ISR.
The defaults expect an approximately 1–2 ms high delimiter between 64-bit
packets and a roughly 47 ms gap between bursts. High pulses of at least
`sync_us` delimit packets; edge silence of `gap_us` ends a burst.

The last three packets are retained rather than assuming exactly 70:
status, voltage, and current/power. A burst needs at least 60 complete
packets by default; 70 and 71 are accepted. Partial/overlong packets reject
the entire burst. Capture starts after a delimiter and discards an initial
partial packet. A one-frame mailbox keeps the latest burst if the main
loop is delayed. Wi-Fi can still interfere with interrupts; bad frames are
rejected where detectable, but this two-wire interface has no verified
checksum and cannot detect every corrupted bit.

Default byte checks reproduce the article's status and zero-byte pattern.
The voltage and power scales deliberately reproduce its empirical formulas:

```
volts = 2 * (voltage_packet[5] + voltage_packet[6] / 255)
watts = (power_packet[5] * 255 + power_packet[6]
         + power_packet[7] / 255) / 2
```

Indexes are zero based. Base 255 comes from that article; it is not a
verified fixed-point register specification. This is a starting decoder,
not confirmation of the ORNO's scaling. Configurable `voltage_scale` and
`power_scale` multiply the results. Sanity limits are 80–300 V and 0–4500 W.

True RMS current and power factor are deliberately omitted: `P / V` is not
true RMS current for a general AC load. Raw current-register bytes are
retained in the frame tail so they can be investigated later.

## First live check

Monitor `orno_wat_408/debug` through an MQTT client or:

```sh
esphome logs orno.yaml
```

Look for `Packets=... malformed=... accepted=... rejected=... tail=...`.
The 24 tail bytes are the final three 8-byte packets. Compare the readings
with the meter display at no load and at several known loads, including a
resistive load. Do this before creating energy totals or automations.

- **No new frames:** verify GPIO definitions, whether clock pulses exist,
  and whether `clock_inverted` must be true. Clock inversion also changes
  which physical edge is sampled and which clock level is the delimiter.
- **Malformed frames:** check polarity, signal quality and timing. More
  Wi-Fi activity may reveal capture loss. Do not mask malformed frames.
- **Complete frames rejected:** inspect the tail. `data_inverted` inverts
  all sampled bits; `invert_power_bytes` only complements the final three
  power bytes (a variation noted in the article). They solve different
  cases. Default status validation remains strict.
- **A different status format:** `validate_status: false` is available for
  investigation, but weakens validation. Change it only after examining
  raw frames and retain the length/timing checks.
- **Fewer packets:** `minimum_packets` can be adjusted once the real burst
  format is established. `sync_us` and `gap_us` are integer microseconds.

If the initial decoder fails, share several complete debug lines together
with the meter display's voltage, watts and amps at those times. Those
captures are the next evidence needed to adapt this to your exact unit.

## Energy

This version does not read the meter's stored kWh total. Once power has
been validated, Home Assistant's Integral helper can estimate energy in
kWh from watts (metric prefix `k`, time unit `h`), optionally followed by a
Utility Meter helper. Missing measurements create gaps in that estimate;
it will not reproduce the meter's historical total.

## Offline test

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/protocol_test.cpp -o /tmp/orno_protocol_test
/tmp/orno_protocol_test
```

Synthetic tests cover delimiter alignment, the article's byte examples,
70/71-packet bursts, inversion of power bytes, partial/extra bits, recovery,
timer wraparound, starting mid-packet, and ISR completion after an idle gap.
These are not a replacement for compiling the full firmware and testing
the hardware.

## References

- Original protocol investigation:
  https://gizmosnack.blogspot.com/2014/10/power-plug-energy-meter-hack.html
- ESPHome external components:
  https://esphome.io/components/external_components/
- ESPHome MQTT:
  https://esphome.io/components/mqtt/
- ORNO manual (does not document this internal interface):
  https://files.orno.pl/manuals/OR-WAT-408_manual_PL.pdf
