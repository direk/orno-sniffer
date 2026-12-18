"""Run with a Python environment containing ESPHome: python tests/pin_config_test.py."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    with tempfile.TemporaryDirectory(prefix="orno-pin-test-") as temporary:
        path = Path(temporary) / "test.yaml"
        base = f"""esphome:
  name: orno-pin-test
esp8266:
  board: esp12e
external_components:
  - source:
      type: local
      path: {ROOT / 'components'}
    components: [orno_sniffer]
sensor:
  - platform: orno_sniffer
    voltage:
      name: Voltage
    power:
      name: Power
"""
        cases = [
            ("defaults", "", True, "data_pin: 5", "clock_pin: 4"),
            ("custom", "    data_pin: GPIO12\n    clock_pin: GPIO14\n", True,
             "data_pin: 12", "clock_pin: 14"),
            ("duplicate", "    data_pin: GPIO4\n    clock_pin: GPIO4\n", False,
             "must use different GPIOs", ""),
            ("clock16", "    clock_pin: GPIO16\n", False, "GPIO16 cannot interrupt", ""),
            ("data16", "    data_pin: GPIO16\n", False, "GPIO16 cannot interrupt", ""),
            ("flash6", "    data_pin: GPIO6\n", False, "flash interface", ""),
            ("flash9", "    clock_pin: GPIO9\n", False, "flash interface", ""),
            ("negative", "    data_pin: -1\n", False, "Invalid pin number", ""),
            ("analog", "    data_pin: GPIO17\n", False, "analog-only", ""),
            ("output", "    data_pin:\n      number: GPIO5\n      mode: OUTPUT\n",
             False, "only supports pin numbers", ""),
        ]
        for name, options, valid, first, second in cases:
            path.write_text(base + options)
            result = subprocess.run(
                [sys.executable, "-m", "esphome", "config", str(path)],
                capture_output=True, text=True,
            )
            output = result.stdout + result.stderr
            assert (result.returncode == 0) == valid, f"{name}:\n{output}"
            assert first in output and second in output, f"{name}:\n{output}"
            print(f"PASS {name}")


if __name__ == "__main__":
    main()
