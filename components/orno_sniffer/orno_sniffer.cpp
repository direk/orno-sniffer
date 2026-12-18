#include "orno_sniffer.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include <Arduino.h>
#include <cmath>

#ifndef USE_ESP8266
#error "This component currently supports ESP8266 only"
#endif

namespace esphome { namespace orno_sniffer {
static const char *const TAG = "orno_sniffer";

void IRAM_ATTR OrnoSniffer::gpio_intr_(OrnoSniffer *arg) {
  // One register read samples both signals. Never log, allocate, wait, publish,
  // or perform floating point arithmetic from this interrupt handler.
  const uint32_t pins = GPI;
  const bool high = bool(pins & arg->clock_mask_) != arg->clock_inverted_;
  const bool data = bool(pins & arg->data_mask_) != arg->data_inverted_;
  arg->capture_.edge(esphome::micros(), high, data);
}

void OrnoSniffer::setup() {
  // Passive inputs only. No pullups and no SPI clock output.
  pinMode(data_pin_, INPUT);
  pinMode(clock_pin_, INPUT);
  attachInterruptArg(digitalPinToInterrupt(clock_pin_),
                     reinterpret_cast<void (*)(void *)>(gpio_intr_), this, CHANGE);
}

void OrnoSniffer::loop() {
  Frame frame;
  bool ready;
  {
    InterruptLock lock;
    capture_.idle(esphome::micros());
    ready = capture_.take(frame);
  }
  if (!ready)
    return;
  last_frame_ = frame;
  have_frame_ = true;
  Reading reading;
  if (!decode(frame, reading, invert_power_, validate_status_, minimum_packets_,
              voltage_scale_, power_scale_)) {
    ++rejected_;
    return;
  }
  ++accepted_;
  latest_ = reading;
  last_valid_ms_ = esphome::millis();
  have_reading_ = true;
  published_stale_ = false;
}

void OrnoSniffer::update() {
  // Raw frame diagnostics are available through ESPHome API logs.
  if (have_frame_) {
    // Keep formatting independent of ESPHome's version-specific hex helpers.
    static constexpr char HEX_DIGITS[] = "0123456789ABCDEF";
    char tail_hex[sizeof(last_frame_.tail) * 3];
    for (size_t i = 0; i < sizeof(last_frame_.tail); ++i) {
      tail_hex[i * 3] = HEX_DIGITS[last_frame_.tail[i] >> 4];
      tail_hex[i * 3 + 1] = HEX_DIGITS[last_frame_.tail[i] & 0x0F];
      tail_hex[i * 3 + 2] = i + 1 == sizeof(last_frame_.tail) ? '\0' : '.';
    }
    ESP_LOGD(TAG, "Packets=%u malformed=%s accepted=%lu rejected=%lu tail=%s",
             last_frame_.packets, YESNO(last_frame_.malformed),
             (unsigned long) accepted_, (unsigned long) rejected_,
             tail_hex);
    have_frame_ = false;
  } else {
    ESP_LOGD(TAG, "No new frames; accepted=%lu rejected=%lu",
             (unsigned long) accepted_, (unsigned long) rejected_);
  }
  if (!have_reading_ || uint32_t(esphome::millis() - last_valid_ms_) > stale_after_ms_) {
    status_set_warning("No recent valid meter frame");
    if (!published_stale_) {
      if (voltage_sensor_ != nullptr) voltage_sensor_->publish_state(NAN);
      if (power_sensor_ != nullptr) power_sensor_->publish_state(NAN);
      published_stale_ = true;
    }
    return;
  }
  status_clear_warning();
  if (voltage_sensor_ != nullptr) voltage_sensor_->publish_state(latest_.voltage);
  if (power_sensor_ != nullptr) power_sensor_->publish_state(latest_.power);
}

void OrnoSniffer::dump_config() {
  ESP_LOGCONFIG(TAG, "ORNO experimental passive sniffer: SDO=GPIO%d SCK=GPIO%d", data_pin_, clock_pin_);
  ESP_LOGCONFIG(TAG, "Clock inverted=%s data inverted=%s power bytes inverted=%s status check=%s",
                YESNO(clock_inverted_), YESNO(data_inverted_), YESNO(invert_power_), YESNO(validate_status_));
  ESP_LOGCONFIG(TAG, "Minimum packets=%u sync=%luus gap=%luus",
                minimum_packets_, (unsigned long) capture_.sync_us, (unsigned long) capture_.gap_us);
  LOG_SENSOR("  ", "Voltage", voltage_sensor_);
  LOG_SENSOR("  ", "Power", power_sensor_);
  LOG_UPDATE_INTERVAL(this);
}
}}
