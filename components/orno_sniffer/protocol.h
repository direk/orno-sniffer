#pragma once
#include <stdint.h>

// Hardware-independent capture state machine. All ISR paths are inlined;
// volatile arrays prevent the compiler replacing small loops with flash memcpy.
#define ORNO_INLINE inline __attribute__((always_inline))

namespace esphome { namespace orno_sniffer {

struct Frame {
  uint8_t tail[24]{};  // Last three 8-byte packets, oldest first.
  uint16_t packets{0};
  bool malformed{false};
};

class Capture {
 public:
  uint32_t sync_us{1000};
  uint32_t gap_us{10000};

  ORNO_INLINE void edge(uint32_t now, bool high, bool data) {
    if (active_ && uint32_t(now - last_edge_) >= gap_us)
      finish_frame_();
    active_ = true;
    last_edge_ = now;
    if (high) {
      rise_ = now;
      sampled_ = data;
      pending_ = true;
      return;
    }
    if (!pending_)
      return;
    pending_ = false;
    if (uint32_t(now - rise_) >= sync_us) {
      // The long high clock pulse is a delimiter, never a data bit.
      finish_packet_();
      synced_ = true;
    } else if (synced_) {
      if (bits_ < 64) {
        const uint8_t index = bits_ >> 3;
        // A byte's previous contents are completely shifted out after 8 bits.
        packet_[index] = uint8_t((packet_[index] << 1) | sampled_);
      }
      if (bits_ < 65)
        ++bits_;
    }
  }

  // Call with interrupts locked, as this shares state with edge().
  ORNO_INLINE void idle(uint32_t now) {
    if (active_ && uint32_t(now - last_edge_) >= gap_us)
      finish_frame_();
  }

  ORNO_INLINE bool take(Frame &out) {
    if (!ready_)
      return false;
    for (uint8_t i = 0; i < 24; ++i)
      out.tail[i] = ready_tail_[i];
    out.packets = ready_packets_;
    out.malformed = ready_malformed_;
    ready_ = false;
    return true;
  }

 protected:
  ORNO_INLINE void finish_packet_() {
    if (bits_ == 64) {
      for (uint8_t i = 0; i < 16; ++i)
        tail_[i] = tail_[i + 8];
      for (uint8_t i = 0; i < 8; ++i)
        tail_[i + 16] = packet_[i];
      if (packets_ < 65535)
        ++packets_;
    } else if (bits_ != 0) {
      malformed_ = true;
    }
    bits_ = 0;
  }

  ORNO_INLINE void finish_frame_() {
    finish_packet_();
    if (packets_ != 0 || malformed_) {
      for (uint8_t i = 0; i < 24; ++i)
        ready_tail_[i] = tail_[i];
      ready_packets_ = packets_;
      ready_malformed_ = malformed_;
      ready_ = true;  // Mailbox: latest burst wins if main loop is delayed.
    }
    packets_ = 0;
    malformed_ = false;
    synced_ = false;
    pending_ = false;
    active_ = false;
  }

  volatile uint8_t packet_[8]{};
  volatile uint8_t tail_[24]{};
  volatile uint8_t ready_tail_[24]{};
  volatile uint16_t ready_packets_{0};
  volatile bool ready_malformed_{false};
  volatile bool ready_{false};
  uint32_t last_edge_{0}, rise_{0};
  uint16_t packets_{0};
  uint8_t bits_{0};
  bool active_{false}, pending_{false}, synced_{false};
  bool sampled_{false}, malformed_{false};
};

struct Reading {
  float voltage;
  float power;
};

inline bool decode(const Frame &frame, Reading &out, bool invert_power,
                   bool validate_status, uint16_t minimum_packets,
                   float voltage_scale, float power_scale) {
  if (frame.malformed || frame.packets < minimum_packets || frame.packets < 3)
    return false;
  const auto *s = frame.tail;
  const auto *v = frame.tail + 8;
  const auto *p = frame.tail + 16;
  if (validate_status) {
    // Status immediately before the final voltage/current+power packets.
    // Bit 6 was observed to vary in the source article's status byte.
    for (uint8_t i = 0; i < 5; ++i)
      if (s[i] != 0)
        return false;
    if ((s[5] & 0xBF) != 0x90 || s[6] != 3 || s[7] != 0xC1)
      return false;
    for (uint8_t i = 0; i < 5; ++i)
      if (v[i] != 0)
        return false;
    if (p[0] != 0 || p[4] != 0)
      return false;
  }
  // Reproduce the article's empirical scale (base 255), not a claim about
  // the IC's register encoding. Calibrate against the display before use.
  const float voltage = 2.0f * (v[5] + v[6] / 255.0f) * voltage_scale;
  const uint8_t a = invert_power ? uint8_t(~p[5]) : p[5];
  const uint8_t b = invert_power ? uint8_t(~p[6]) : p[6];
  const uint8_t c = invert_power ? uint8_t(~p[7]) : p[7];
  const float power = (a * 255.0f + b + c / 255.0f) / 2.0f * power_scale;
  // Broad sanity limits; these are not substitutes for a checksum.
  if (!(voltage >= 80.0f && voltage <= 300.0f && power >= 0.0f && power <= 4500.0f))
    return false;
  out = {voltage, power};
  return true;
}

}}  // namespace esphome::orno_sniffer
