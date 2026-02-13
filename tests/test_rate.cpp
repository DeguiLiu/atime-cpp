#include <catch2/catch.hpp>
#include <atime/time.hpp>

using atime::Duration;
using atime::Rate;

// ============================================================================
// Construction
// ============================================================================

TEST_CASE("Rate construction", "[rate]") {
  SECTION("From Duration") {
    Rate rate(Duration::Milliseconds(20));
    REQUIRE(rate.ExpectedCycleTime() == Duration::Milliseconds(20));
  }

  SECTION("From hz literal") {
    using namespace atime::literals;
    Rate rate(50_hz);
    REQUIRE(rate.ExpectedCycleTime() == Duration::Nanoseconds(20000000));
  }
}

// ============================================================================
// Sleep returns true on time
// ============================================================================

TEST_CASE("Rate Sleep returns true when on time", "[rate]") {
  Rate rate(Duration::Milliseconds(50));
  // No work done, so sleep should easily meet deadline
  bool on_time = rate.Sleep();
  REQUIRE(on_time);
}

// ============================================================================
// Sleep returns false on overrun
// ============================================================================

TEST_CASE("Rate Sleep returns false on overrun", "[rate]") {
  Rate rate(Duration::Milliseconds(10));
  // Burn more than 10ms to cause overrun
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  bool on_time = rate.Sleep();
  REQUIRE_FALSE(on_time);
}

// ============================================================================
// CycleTime
// ============================================================================

TEST_CASE("Rate CycleTime reflects actual time", "[rate]") {
  Rate rate(Duration::Milliseconds(50));
  std::this_thread::sleep_for(std::chrono::milliseconds(10));
  rate.Sleep();
  auto cycle = rate.CycleTime();
  // Should be approximately the sleep time plus overhead (~10ms + some)
  REQUIRE(cycle.ToMillisecond() >= 5);  // At least some time passed
}

// ============================================================================
// Statistics
// ============================================================================

TEST_CASE("Rate statistics tracking", "[rate]") {
  Rate rate(Duration::Milliseconds(30));

  rate.Sleep();
  rate.Sleep();

  const auto& stats = rate.statistics();
  REQUIRE(stats.count == 2);
  REQUIRE(stats.min_ns > 0);
  REQUIRE(stats.max_ns >= stats.min_ns);
  REQUIRE(stats.sum_ns > 0);
}

TEST_CASE("Rate statistics overrun count", "[rate]") {
  Rate rate(Duration::Milliseconds(5));

  // Force overrun
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  rate.Sleep();

  REQUIRE(rate.statistics().overrun_count >= 1);
}

TEST_CASE("Rate statistics Average", "[rate]") {
  Rate rate(Duration::Milliseconds(30));
  rate.Sleep();
  rate.Sleep();

  auto avg = rate.statistics().Average();
  REQUIRE(!avg.IsZero());
  REQUIRE(avg.ToNanosecond() > 0);
}

// ============================================================================
// Reset
// ============================================================================

TEST_CASE("Rate Reset clears statistics", "[rate]") {
  Rate rate(Duration::Milliseconds(20));
  rate.Sleep();
  REQUIRE(rate.statistics().count == 1);

  rate.Reset();
  REQUIRE(rate.statistics().count == 0);
  REQUIRE(rate.statistics().overrun_count == 0);
}
