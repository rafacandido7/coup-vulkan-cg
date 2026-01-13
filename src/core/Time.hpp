#pragma once
#include <chrono>

namespace time {
struct FrameTimer {
  std::chrono::steady_clock::time_point last =
      std::chrono::steady_clock::now();

  double dt = 0.0;
  double fps = 0.0;

  void tick() {
    auto now = std::chrono::steady_clock::now();
    dt = std::chrono::duration<double>(now - last).count();
    last = now;
    fps = dt > 0.0 ? 1.0 / dt : 0.0;
  }
};
}
