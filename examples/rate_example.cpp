/**
 * @file rate_example.cpp
 * @brief Rate controller with statistics output.
 *
 * Demonstrates fixed-frequency loop with deadline tracking,
 * overrun detection, and cycle statistics.
 */

#include <atime/time.hpp>

#include <cstdio>
#include <cstdlib>

// Simulate variable workload
static volatile int64_t g_sink = 0;

static void SimulateWork(int iterations) {
  for (int i = 0; i < iterations; ++i) {
    g_sink += static_cast<int64_t>(i) * i;
  }
}

int main() {
  using namespace atime::literals;

  // 20 Hz rate controller (50ms period)
  atime::Rate rate(20_hz);

  std::printf("Rate Example: 20 Hz (50ms period)\n");
  std::printf("Running 20 cycles with variable workload...\n\n");

  constexpr int kCycles = 20;
  for (int i = 0; i < kCycles; ++i) {
    // Variable workload: some cycles take longer
    int load = (i % 5 == 4) ? 5000000 : 500000;
    SimulateWork(load);

    bool on_time = rate.Sleep();

    // Print status every 5 cycles
    if ((i + 1) % 5 == 0) {
      char cycle_buf[32];
      rate.CycleTime().ToChars(cycle_buf, sizeof(cycle_buf));
      std::printf("  Cycle %2d: actual=%ss  on_time=%s\n", i + 1, cycle_buf,
                  on_time ? "yes" : "NO (overrun)");
    }
  }

  // Print statistics
  const auto& stats = rate.statistics();
  char min_buf[32], max_buf[32], avg_buf[32];
  stats.Min().ToChars(min_buf, sizeof(min_buf));
  stats.Max().ToChars(max_buf, sizeof(max_buf));
  stats.Average().ToChars(avg_buf, sizeof(avg_buf));

  std::printf("\n--- Statistics (%u cycles) ---\n", stats.count);
  std::printf("  Expected:  %lld ms\n",
              static_cast<long long>(
                  rate.ExpectedCycleTime().ToMillisecond()));
  std::printf("  Min cycle: %ss\n", min_buf);
  std::printf("  Max cycle: %ss\n", max_buf);
  std::printf("  Avg cycle: %ss\n", avg_buf);
  std::printf("  Overruns:  %u / %u\n", stats.overrun_count, stats.count);

  return 0;
}
