#include <catch2/catch.hpp>
#include <atime/time.hpp>

using namespace atime::literals;
using atime::Duration;

// ============================================================================
// Integer literals
// ============================================================================

TEST_CASE("Literal _ns", "[literals]") {
  auto d = 12345_ns;
  REQUIRE(d.ToNanosecond() == 12345);
}

TEST_CASE("Literal _us", "[literals]") {
  auto d = 500_us;
  REQUIRE(d.ToNanosecond() == 500000);
  REQUIRE(d.ToMicrosecond() == 500);
}

TEST_CASE("Literal _ms", "[literals]") {
  auto d = 100_ms;
  REQUIRE(d.ToMillisecond() == 100);
  REQUIRE(d.ToNanosecond() == 100000000LL);
}

TEST_CASE("Literal _s integer", "[literals]") {
  auto d = 5_s;
  REQUIRE(d.ToSecond() == Approx(5.0));
}

TEST_CASE("Literal _s floating-point", "[literals]") {
  auto d = 1.5_s;
  REQUIRE(d.ToNanosecond() == 1500000000LL);
  REQUIRE(d.ToSecond() == Approx(1.5));
}

TEST_CASE("Literal _min", "[literals]") {
  auto d = 2_min;
  REQUIRE(d.ToSecond() == Approx(120.0));
}

TEST_CASE("Literal _hz", "[literals]") {
  auto d = 50_hz;
  // 50 Hz = 20ms period = 20000000 ns
  REQUIRE(d.ToNanosecond() == 20000000LL);
  REQUIRE(d.ToMillisecond() == 20);
}

TEST_CASE("Literal _hz 1000", "[literals]") {
  auto d = 1000_hz;
  REQUIRE(d.ToNanosecond() == 1000000LL);
  REQUIRE(d.ToMicrosecond() == 1000);
}

// ============================================================================
// Constexpr literals
// ============================================================================

TEST_CASE("Literals are constexpr", "[literals]") {
  constexpr auto d = 100_ms;
  static_assert(d.ToMillisecond() == 100, "literal constexpr");
  REQUIRE(d.ToMillisecond() == 100);
}

// ============================================================================
// Literal arithmetic
// ============================================================================

TEST_CASE("Literal arithmetic", "[literals]") {
  auto total = 1_s + 500_ms;
  REQUIRE(total.ToMillisecond() == 1500);

  auto diff = 2_s - 500_ms;
  REQUIRE(diff.ToMillisecond() == 1500);
}

TEST_CASE("Literal comparison", "[literals]") {
  REQUIRE(100_ms < 1_s);
  REQUIRE(1000_ms == 1_s);
  REQUIRE(500_us < 1_ms);
}
