#include "../components/orno_sniffer/protocol.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace esphome::orno_sniffer;
using Packet = std::array<uint8_t, 8>;
const Packet STATUS{0, 0, 0, 0, 0, 0x10, 3, 0xC1};
const Packet READY{0, 0, 0, 0, 0, 0x90, 3, 0xC1};
const Packet VOLTAGE{0, 0, 0, 0, 0, 115, 238, 249};
const Packet POWER{0, 0, 2, 168, 0, 0, 90, 248};

struct Bus {
  Capture cap;
  uint32_t t{100};
  void delimiter() {
    t += 20; cap.edge(t, true, false);
    t += 1500; cap.edge(t, false, false);
  }
  void packet(const Packet &p, int bits = 64) {
    delimiter();
    for (int bit = 0; bit < bits; ++bit) {
      bool data = bool(p[bit / 8] & (0x80 >> (bit % 8)));
      t += 20; cap.edge(t, true, data);
      // Change data on the falling edge to verify rising-edge sampling.
      t += 20; cap.edge(t, false, !data);
    }
  }
  void burst(int count = 70, bool inverted_power = false, int voltage_bits = 64) {
    for (int i = 0; i < count - 3; ++i) packet(STATUS);
    packet(READY);
    packet(VOLTAGE, voltage_bits);
    Packet p = POWER;
    if (inverted_power) for (int i = 5; i < 8; ++i) p[i] ^= 0xFF;
    packet(p);
  }
  Frame flush() {
    t += 10001;
    cap.idle(t);
    Frame f;
    assert(cap.take(f));
    Frame extra;
    assert(!cap.take(extra));
    return f;
  }
};

bool read(const Frame &f, Reading &r, bool inverted = false) {
  return decode(f, r, inverted, true, 60, 1, 1);
}

int main() {
  Reading r{};
  {
    Bus b; b.burst(); auto f = b.flush();
    assert(f.packets == 70 && !f.malformed && read(f, r));
    assert(std::fabs(r.voltage - 231.86667f) < 0.001f);
    assert(std::fabs(r.power - 45.486275f) < 0.001f);
    f.tail[5] = 0xD0; assert(read(f, r));
    f.tail[5] = 0x10; assert(!read(f, r));
    assert(decode(f, r, false, false, 60, 1, 1));
  }
  {
    Bus b; b.burst(71); auto f = b.flush();
    assert(f.packets == 71 && read(f, r));
    // Consecutive bursts must start cleanly.
    b.burst(70); f = b.flush(); assert(f.packets == 70 && read(f, r));
  }
  {
    Bus b; b.burst(70, true); auto f = b.flush();
    assert(!read(f, r)); assert(read(f, r, true));
  }
  {
    Bus b; b.burst(70, false, 63); auto f = b.flush();
    assert(f.malformed && !read(f, r));
    b.burst(); f = b.flush(); assert(read(f, r));
  }
  {
    Bus b; b.burst();
    // Additional data bit before the final idle invalidates the burst.
    b.t += 20; b.cap.edge(b.t, true, false);
    b.t += 20; b.cap.edge(b.t, false, false);
    auto f = b.flush(); assert(f.malformed && !read(f, r));
  }
  {
    Bus b; b.burst(3); auto f = b.flush(); assert(!read(f, r));
    assert(decode(f, r, false, true, 3, 1, 1));
    f.tail[13] = 0; f.tail[14] = 0; assert(!read(f, r));
  }
  {
    Bus b; b.t = UINT32_MAX - 10000; b.burst();
    auto f = b.flush(); assert(read(f, r));
  }
  {
    Bus b;
    // Start halfway through an unknown packet; wait for a real delimiter.
    for (int i = 0; i < 19; ++i) {
      b.t += 20; b.cap.edge(b.t, true, true);
      b.t += 20; b.cap.edge(b.t, false, true);
    }
    b.burst(); auto f = b.flush(); assert(read(f, r));
  }
  {
    Bus b; b.burst();
    // Main loop can miss the idle interval: ISR completes the old burst
    // on the next edge, independently of polling frequency.
    b.t += 20000; b.cap.edge(b.t, true, false);
    Frame f; assert(b.cap.take(f) && read(f, r));
  }
  std::puts("All synthetic capture/decoder tests passed.");
}
