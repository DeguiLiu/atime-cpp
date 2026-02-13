#include <catch2/catch.hpp>
#include <atime/time.hpp>

using atime::Duration;

// ============================================================================
// Named Constructors
// ============================================================================

TEST_CASE("Duration named constructors", "[duration]") {
  SECTION("Nanoseconds") {
    auto d = Duration::Nanoseconds(12345);
    REQUIRE(d.ToNanosecond() == 12345);
  }

  SECTION("Microseconds") {
    auto d = Duration::Microseconds(100);
    REQUIRE(d.ToNanosecond() == 100000);
    REQUIRE(d.ToMicrosecond() == 100);
  }

  SECTION("Milliseconds") {
    auto d = Duration::Milliseconds(250);
    REQUIRE(d.ToNanosecond() == 250000000LL);
    REQUIRE(d.ToMillisecond() == 250);
  }

  SECTION("Seconds integer") {
    auto d = Duration::Seconds(static_cast<int64_t>(3));
    REQUIRE(d.ToNanosecond() == 3000000000LL);
    REQUIRE(d.ToSecond() == Approx(3.0));
  }

  SECTION("Seconds double") {
    auto d = Duration::Seconds(1.5);
    REQUIRE(d.ToNanosecond() == 1500000000LL);
    REQUIRE(d.ToSecond() == Approx(1.5));
  }

  SECTION("Minutes") {
    auto d = Duration::Minutes(2);
    REQUIRE(d.ToSecond() == Approx(120.0));
  }

  SECTION("Zero") {
    auto d = Duration::Zero();
    REQUIRE(d.IsZero());
    REQUIRE(d.ToNanosecond() == 0);
  }

  SECTION("Default constructor is zero") {
    Duration d;
    REQUIRE(d.IsZero());
  }
}

// ============================================================================
// Constexpr
// ============================================================================

TEST_CASE("Duration constexpr operations", "[duration]") {
  constexpr auto d1 = Duration::Milliseconds(100);
  constexpr auto d2 = Duration::Milliseconds(200);
  constexpr auto sum = d1 + d2;
  constexpr auto diff = d2 - d1;

  static_assert(sum.ToMillisecond() == 300, "constexpr add");
  static_assert(diff.ToMillisecond() == 100, "constexpr sub");
  static_assert(d1 < d2, "constexpr compare");
  static_assert(!d1.IsZero(), "constexpr IsZero");
  static_assert(Duration::Zero().IsZero(), "constexpr Zero");

  REQUIRE(sum.ToMillisecond() == 300);
}

// ============================================================================
// Arithmetic
// ============================================================================

TEST_CASE("Duration arithmetic", "[duration]") {
  auto d1 = Duration::Milliseconds(100);
  auto d2 = Duration::Milliseconds(200);

  SECTION("Addition") { REQUIRE((d1 + d2).ToMillisecond() == 300); }

  SECTION("Subtraction") { REQUIRE((d2 - d1).ToMillisecond() == 100); }

  SECTION("Negation") {
    auto neg = -d1;
    REQUIRE(neg.ToNanosecond() == -100000000LL);
    REQUIRE(neg.IsNegative());
  }

  SECTION("Scale") {
    auto scaled = d1 * 2.5;
    REQUIRE(scaled.ToMillisecond() == 250);
  }

  SECTION("Compound assignment") {
    d1 += Duration::Milliseconds(50);
    REQUIRE(d1.ToMillisecond() == 150);

    d1 -= Duration::Milliseconds(30);
    REQUIRE(d1.ToMillisecond() == 120);

    d1 *= 2.0;
    REQUIRE(d1.ToMillisecond() == 240);
  }
}

// ============================================================================
// Comparison
// ============================================================================

TEST_CASE("Duration comparison", "[duration]") {
  auto d100 = Duration::Milliseconds(100);
  auto d200 = Duration::Milliseconds(200);
  auto d100b = Duration::Milliseconds(100);

  REQUIRE(d100 == d100b);
  REQUIRE(d100 != d200);
  REQUIRE(d100 < d200);
  REQUIRE(d200 > d100);
  REQUIRE(d100 <= d100b);
  REQUIRE(d100 <= d200);
  REQUIRE(d200 >= d100);
  REQUIRE(d100 >= d100b);
}

// ============================================================================
// Negative Duration
// ============================================================================

TEST_CASE("Duration negative values", "[duration]") {
  auto d = Duration::Nanoseconds(-500000000LL);
  REQUIRE(d.IsNegative());
  REQUIRE(!d.IsZero());
  REQUIRE(d.ToSecond() == Approx(-0.5));
  REQUIRE(d.ToMillisecond() == -500);
}

// ============================================================================
// ToChars
// ============================================================================

TEST_CASE("Duration ToChars", "[duration]") {
  char buf[32];

  SECTION("Positive duration") {
    Duration::Milliseconds(100).ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "0.100000000");
  }

  SECTION("Negative duration") {
    Duration::Seconds(-1.5).ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "-1.500000000");
  }

  SECTION("Zero") {
    Duration::Zero().ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "0.000000000");
  }

  SECTION("Large value") {
    Duration::Seconds(static_cast<int64_t>(3600)).ToChars(buf, sizeof(buf));
    REQUIRE(std::string(buf) == "3600.000000000");
  }
}
