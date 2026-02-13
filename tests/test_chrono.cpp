#include <catch2/catch.hpp>
#include <chrono>
#include <atime/time.hpp>

using atime::Duration;
using atime::Time;

// ============================================================================
// Duration <-> chrono::duration
// ============================================================================

TEST_CASE("Duration FromChrono milliseconds", "[chrono]") {
  auto d = Duration::FromChrono(std::chrono::milliseconds(100));
  REQUIRE(d.ToMillisecond() == 100);
  REQUIRE(d.ToNanosecond() == 100000000LL);
}

TEST_CASE("Duration FromChrono microseconds", "[chrono]") {
  auto d = Duration::FromChrono(std::chrono::microseconds(500));
  REQUIRE(d.ToMicrosecond() == 500);
}

TEST_CASE("Duration FromChrono seconds", "[chrono]") {
  auto d = Duration::FromChrono(std::chrono::seconds(3));
  REQUIRE(d.ToSecond() == Approx(3.0));
}

TEST_CASE("Duration ToChrono milliseconds", "[chrono]") {
  auto d = Duration::Milliseconds(250);
  auto chrono_ms = d.ToChrono<std::chrono::milliseconds>();
  REQUIRE(chrono_ms.count() == 250);
}

TEST_CASE("Duration ToChrono microseconds", "[chrono]") {
  auto d = Duration::Microseconds(1234);
  auto chrono_us = d.ToChrono<std::chrono::microseconds>();
  REQUIRE(chrono_us.count() == 1234);
}

TEST_CASE("Duration ToChrono nanoseconds", "[chrono]") {
  auto d = Duration::Nanoseconds(987654321);
  auto chrono_ns = d.ToChrono<std::chrono::nanoseconds>();
  REQUIRE(chrono_ns.count() == 987654321);
}

// ============================================================================
// Duration chrono roundtrip
// ============================================================================

TEST_CASE("Duration chrono roundtrip", "[chrono]") {
  auto original = std::chrono::milliseconds(42);
  auto d = Duration::FromChrono(original);
  auto back = d.ToChrono<std::chrono::milliseconds>();
  REQUIRE(back == original);
}

TEST_CASE("Duration chrono truncation", "[chrono]") {
  // 1500000 ns = 1.5 ms -> truncated to 1 ms
  auto d = Duration::Nanoseconds(1500000);
  auto ms = d.ToChrono<std::chrono::milliseconds>();
  REQUIRE(ms.count() == 1);  // Truncated

  auto us = d.ToChrono<std::chrono::microseconds>();
  REQUIRE(us.count() == 1500);  // No truncation
}

// ============================================================================
// Time -> chrono::time_point
// ============================================================================

TEST_CASE("Time ToTimePoint system_clock", "[chrono]") {
  auto t = Time::FromNanoseconds(1000000000ULL);  // 1 second
  auto tp = t.ToTimePoint<std::chrono::system_clock>();
  auto sec = std::chrono::time_point_cast<std::chrono::seconds>(tp);
  REQUIRE(sec.time_since_epoch().count() == 1);
}

TEST_CASE("Time Now to TimePoint roundtrip", "[chrono]") {
  auto before = std::chrono::system_clock::now();
  auto t = Time::Now();
  auto after = std::chrono::system_clock::now();

  auto tp = t.ToTimePoint<std::chrono::system_clock>();
  REQUIRE(tp >= before);
  REQUIRE(tp <= after);
}
