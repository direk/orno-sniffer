#pragma once
#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "protocol.h"

namespace esphome { namespace orno_sniffer {

class OrnoSniffer : public PollingComponent {
 public:
  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void set_voltage_sensor(sensor::Sensor *sensor) { voltage_sensor_ = sensor; }
  void set_power_sensor(sensor::Sensor *sensor) { power_sensor_ = sensor; }
  void set_data_pin(uint8_t pin) { data_pin_ = pin; data_mask_ = 1UL << pin; }
  void set_clock_pin(uint8_t pin) { clock_pin_ = pin; clock_mask_ = 1UL << pin; }
  void set_clock_inverted(bool v) { clock_inverted_ = v; }
  void set_data_inverted(bool v) { data_inverted_ = v; }
  void set_invert_power_bytes(bool v) { invert_power_ = v; }
  void set_validate_status(bool v) { validate_status_ = v; }
  void set_minimum_packets(uint16_t v) { minimum_packets_ = v; }
  void set_sync_us(uint32_t v) { capture_.sync_us = v; }
  void set_gap_us(uint32_t v) { capture_.gap_us = v; }
  void set_stale_after(uint32_t v) { stale_after_ms_ = v; }
  void set_voltage_scale(float v) { voltage_scale_ = v; }
  void set_power_scale(float v) { power_scale_ = v; }

 protected:
  static void gpio_intr_(OrnoSniffer *arg);
  Capture capture_;
  uint8_t data_pin_{5}, clock_pin_{4};
  uint32_t data_mask_{1UL << 5}, clock_mask_{1UL << 4};
  sensor::Sensor *voltage_sensor_{nullptr};
  sensor::Sensor *power_sensor_{nullptr};
  Frame last_frame_{};
  Reading latest_{};
  uint32_t last_valid_ms_{0}, accepted_{0}, rejected_{0};
  uint32_t stale_after_ms_{15000};
  uint16_t minimum_packets_{60};
  float voltage_scale_{1.0f}, power_scale_{1.0f};
  bool clock_inverted_{false}, data_inverted_{false};
  bool invert_power_{false}, validate_status_{true};
  bool have_reading_{false}, published_stale_{false}, have_frame_{false};
};

}}
