#pragma once

#include <chrono>

class Stopwatch {
  private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point startedAt_ = Clock::now();

  public:
    double seconds() const {
        return std::chrono::duration<double>(Clock::now() - startedAt_).count();
    }
};
