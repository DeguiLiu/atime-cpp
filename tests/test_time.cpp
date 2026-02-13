#include <catch2/catch.hpp>
#include <atime/time.hpp>

using atime::Duration;
using atime::Time;

// ============================================================================
// Named Constructors
// ============================================================================

TEST_CASE("Time named constructors", "[time]") {
  SECTION("FromNanoseconds") {
    auto t = Time::FromNanoseconds(1000000000ULL);
    REQUIRE(t.ToNanosecond() == 1000000000ULL);
    REQUIRE(t.ToSecond() == Approx(1.0));
  }

  SECTION("FromMicroseconds") {
    auto t = Time::FromMicroseconds(1000000ULL);
    REQUIRE(t.ToNanosecond() == 1000000000ULL);  // 1e6 us * 1000 = 1e9 ns
    REQUIRE(t.ToMicrosecond() == 1000000ULL);
  }

  SECTION("FromMilliseconds") {
    auto t = Time::FromMilliseconds(1500ULL);
    REQUIRE(t.ToMillisecond() == 1500ULL);
  }

  SECTION("FromSeconds") {
    auto t = Time::FromSeconds(1.5);
    REQUIRE(t.ToNanosecond() == 1500000000ULL);
    REQUIRE(t.ToSecond() == Approx(1.5));
  }

  SECTION("Max and Min") {
    REQUIRE(Time::Max().ToNanosecond() == UINT64_MAX);
    REQUIRE(Time::Min().ToNanosecond() == 0);
    REQUIRE(Time::Min().IsZero());
  }

  SECTION("Default constructor is zero") {
    Time t;
    REQUIRE(t.IsZero());
  }
}

// ============================================================================
// Constexpr
// ============================================================================

TEST_CASE("Time constexpr operations", "[time]") {
  constexpr auto t1 = Time::FromNanoseconds(100);
  constexpr auto t2 = Time::FromNanoseconds(300);
  constexpr auto diff = t2 - t1;

  static_assert(t1 < t2, "constexpr compare");
  static_assert(diff.ToNanosecond() == 200, "constexpr diff");
  static_assert(Time::Min().IsZero(), "constexpr IsZero");

  REQUIRE(diff.ToNanosecond() == 200);
}

// ============================================================================
// Now and MonoTime
// ============================================================================

TEST_CASE("Time Now returns non-zero", "[time]") {
  auto t = Time::Now();
  REQUIRE(!t.IsZero());
  REQUIRE(t.ToNanosecond() > 0);
}

TEST_CASE("Time MonoTime returns non-zero", "[time]") {
  auto t = Time::MonoTime();
  REQUIRE(!t.IsZero());
}

TEST_CASE("Time MonoTime is monotonic", "[time]") {
  auto t1 = Time::MonoTime();
  auto t2 = Time::MonoTime();
  REQUIRE(t2 >= t1);
}

// ============================================================================
// Arithmetic
// ============================================================================

TEST_CASE("Time arithmetic with Duration", "[time]") {
  auto t1 = Time::FromNanoseconds(100);
  auto d = Duration::Nanoseconds(200);
  auto t2 = Time::FromNanoseconds(300);

  SECTION("Time + Duration") { REQUIRE(t1 + d == t2); }

  SECTION("Time - Duration") { REQUIRE(t2 - d == t1); }

  SECTION("Time - Time = Duration") {
    auto diff = t2 - t1;
    REQUIRE(diff == Duration::Nanoseconds(200));
  }

  SECTION("Compound assignment") {
    auto t = Time::FromNanoseconds(100);
    t += Duration::Nanoseconds(200);
    REQUIRE(t == t2);
    t -= Duration::Nanoseconds(200);
    REQUIRE(t == t1);
  }
}

// ============================================================================
// Comparison
// ============================================================================

TEST_CASE("Time comparison", "[time]") {
  auto t100 = Time::FromNanoseconds(100);
  auto t200 = Time::FromNanoseconds(200);
  auto t100b = Time::FromNanoseconds(100);

  REQUIRE(t100 == t100b);
  REQUIRE(t100 != t200);
  REQUIRE(t100 < t200);
  REQUIRE(t200 > t100);
  REQUIRE(t100 <= t100b);
  REQUIRE(t200 >= t100);
}

// ============================================================================
// ToChars
// ============================================================================

TEST_CASE("Time ToChars", "[time]") {
  char buf[32];

  SECTION("Known timestamp") {
    auto t = Time::FromNanoseconds(1531225311123456789ULL);
    t.ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "1531225311.123456789");
  }

  SECTION("Zero time") {
    Time::Min().ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "0.000000000");
  }

  SECTION("Nanosecond precision") {
    auto t = Time::FromNanoseconds(1000000001ULL);
    t.ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "1.000000001");
  }
}

// ============================================================================
// Chrono interop
// ============================================================================

TEST_CASE("Time ToTimePoint roundtrip", "[time]") {
  auto now = Time::Now();
  auto tp = now.ToTimePoint<std::chrono::system_clock>();
  auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                tp.time_since_epoch())
                .count();
  // Allow small difference due to duration_cast truncation
  REQUIRE(static_cast<uint64_t>(ns) ==
          Approx(now.ToNanosecond()).margin(1000));
}
