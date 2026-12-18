#pragma once
#include "observer.hpp"
#include "nbt/app/car_data.hpp"
namespace methanol_observer {
struct Observer {
  nbt::app::CarData bridge;
  Sample samples[4];
  bool enabled = false;
  void init(bool user_launch) {
    for (auto& s : samples) s = Sample{};
    enabled = user_launch && bridge.init();
  }
  void poll(uint64_t now, bool focused) {
    char discarded[201];
    for (unsigned i = 0; i < 4; ++i) {
      uint64_t seq = 0;
      const bool available = enabled && focused &&
        bridge.read(keys[i], discarded, sizeof discarded, &seq);
      samples[i].update(available, seq, now);
    }
  }
};
}
