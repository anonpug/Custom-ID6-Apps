#pragma once
#include <stdint.h>
namespace methanol_observer {
constexpr const char* keys[] = {
  "driving.gear", "driving.speedActual", "sensors.PDCStatus", "hmi.graphicalContext"
};
enum class Status { missing, baseline, changed, quiet, reset };
struct Sample {
  uint64_t sequence = 0;
  uint64_t observed_ms = 0;
  Status status = Status::missing;
  void update(bool present, uint64_t next, uint64_t now) {
    if (!present) { *this = Sample{}; return; }
    if (status == Status::missing) status = Status::baseline;
    else if (next < sequence || now < observed_ms) status = Status::reset;
    else if (next != sequence) status = Status::changed;
    else {
      if (now - observed_ms >= 3000) status = Status::quiet;
      return;
    }
    sequence = next;
    observed_ms = now;
  }
};
}
