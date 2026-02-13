#include <catch2/catch.hpp>
#include <atime/time.hpp>

using atime::Duration;
using atime::Time;

// ============================================================================
// Duration edge cases
// ============================================================================

TEST_CASE("Duration zero operations", "[edge]") {
  auto zero = Duration::Zero();
  auto d = Duration::Milliseconds(100);

  REQUIRE((d + zero) == d);
  REQUIRE((d - zero) == d);
  REQUIRE((zero + d) == d);
  REQUIRE((d * 0.0).IsZero());
}

TEST_CASE("Duration negation roundtrip", "[edge]") {
  auto d = Duration::Milliseconds(100);
  auto neg = -d;
  auto back = -neg;
  REQUIRE(back == d);
}

TEST_CASE("Duration double negation", "[edge]") {
  auto d = Duration::Nanoseconds(-42);
  REQUIRE((-(-d)) == d);
}

TEST_CASE("Duration large values", "[edge]") {
  // ~292 years in nanoseconds (near int64_t max)
  auto d = Duration::Seconds(static_cast<int64_t>(9000000000LL));
  REQUIRE(d.ToSecond() == Approx(9000000000.0).epsilon(0.001));
}

// ============================================================================
// Time edge cases
// ============================================================================

TEST_CASE("Time Max and Min", "[edge]") {
  REQUIRE(Time::Max() > Time::Min());
  REQUIRE(!Time::Max().IsZero());
  REQUIRE(Time::Min().IsZero());
}

TEST_CASE("Time self-difference is zero", "[edge]") {
  auto t = Time::FromNanoseconds(12345);
  auto diff = t - t;
  REQUIRE(diff.IsZero());
}

TEST_CASE("Time identity with duration zero", "[edge]") {
  auto t = Time::FromNanoseconds(999);
  REQUIRE(t + Duration::Zero() == t);
  REQUIRE(t - Duration::Zero() == t);
}

// ============================================================================
// CycleStats edge cases
// ============================================================================

TEST_CASE("CycleStats Average with zero count", "[edge]") {
  atime::CycleStats stats;
  REQUIRE(stats.Average().IsZero());
}

TEST_CASE("CycleStats initial values", "[edge]") {
  atime::CycleStats stats;
  REQUIRE(stats.count == 0);
  REQUIRE(stats.overrun_count == 0);
  REQUIRE(stats.sum_ns == 0);
  REQUIRE(stats.max_ns == 0);
}

// ============================================================================
// Conversion precision
// ============================================================================

TEST_CASE("Duration microsecond integer division", "[edge]") {
  // 1500 ns / 1000 = 1 (integer truncation, not 1.5)
  auto d = Duration::Nanoseconds(1500);
  REQUIRE(d.ToMicrosecond() == 1);
}

TEST_CASE("Time microsecond integer division", "[edge]") {
  auto t = Time::FromNanoseconds(1500);
  REQUIRE(t.ToMicrosecond() == 1);  // Integer division
}

TEST_CASE("Duration seconds precision", "[edge]") {
  auto d = Duration::Nanoseconds(1);
  REQUIRE(d.ToSecond() == Approx(1e-9));
}

// ============================================================================
// ToChars buffer safety
// ============================================================================

TEST_CASE("ToChars with zero buffer", "[edge]") {
  char buf[1] = {'X'};
  int n = Duration::Milliseconds(100).ToChars(buf, 0);
  REQUIRE(n == 0);
  REQUIRE(buf[0] == 'X');  // Unchanged
}

TEST_CASE("Time ToChars with small buffer", "[edge]") {
  char buf[32] = {};
  Time::FromNanoseconds(1000000000ULL).ToChars(buf, sizeof(buf));
  // "1.000000000"
  REQUIRE(std::string(buf) == "1.000000000");
}
