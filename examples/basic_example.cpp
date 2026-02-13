/**
 * @file basic_example.cpp
 * @brief Basic usage of Duration, Time, and literals.
 */

#include <atime/time.hpp>

#include <cstdio>
#include <iostream>

int main() {
  using namespace atime::literals;

  // ---- Duration with named constructors ----
  auto timeout = atime::Duration::Milliseconds(500);
  auto interval = atime::Duration::Seconds(1.5);

  std::printf("timeout:  %lld ms\n",
              static_cast<long long>(timeout.ToMillisecond()));
  std::printf("interval: %.3f s\n", interval.ToSecond());

  // ---- Duration with literals (concise) ----
  auto d1 = 100_ms;
  auto d2 = 1.5_s;
  auto d3 = 500_us;
  auto period = 50_hz;  // 20ms period for 50Hz

  std::printf("\nd1 = 100_ms  -> %lld ns\n",
              static_cast<long long>(d1.ToNanosecond()));
  std::printf("d2 = 1.5_s   -> %.9f s\n", d2.ToSecond());
  std::printf("d3 = 500_us  -> %lld us\n",
              static_cast<long long>(d3.ToMicrosecond()));
  std::printf("50_hz period -> %lld ms\n",
              static_cast<long long>(period.ToMillisecond()));

  // ---- constexpr compile-time computation ----
  constexpr auto compile_time = 100_ms + 200_ms;
  static_assert(compile_time.ToMillisecond() == 300, "constexpr arithmetic");
  std::printf("\nconstexpr: 100_ms + 200_ms = %lld ms\n",
              static_cast<long long>(compile_time.ToMillisecond()));

  // ---- Duration arithmetic ----
  auto sum = d1 + d2;
  auto half = d2 * 0.5;
  std::printf("\n100ms + 1.5s = %.3f s\n", sum.ToSecond());
  std::printf("1.5s * 0.5   = %.3f s\n", half.ToSecond());

  // ---- Time ----
  auto now = atime::Time::Now();
  auto mono = atime::Time::MonoTime();

  std::printf("\nNow (wall):  %s\n", now.ToString().c_str());
  char buf[32];
  mono.ToChars(buf, sizeof(buf));
  std::printf("MonoTime:    %s\n", buf);

  // ---- Time arithmetic ----
  auto later = now + 500_ms;
  auto diff = later - now;
  std::printf("\nnow + 500ms: %s\n", later.ToString().c_str());
  std::printf("diff:        %lld ms\n",
              static_cast<long long>(diff.ToMillisecond()));

  // ---- Chrono interop ----
  auto chrono_ms = d1.ToChrono<std::chrono::milliseconds>();
  std::printf("\nChrono interop: 100_ms -> chrono::milliseconds(%lld)\n",
              static_cast<long long>(chrono_ms.count()));

  auto from_chrono =
      atime::Duration::FromChrono(std::chrono::microseconds(250));
  std::printf("FromChrono(250us) -> %lld ns\n",
              static_cast<long long>(from_chrono.ToNanosecond()));

  // ---- ToChars (zero heap allocation) ----
  std::printf("\nToChars (stack-based formatting):\n");
  atime::Duration::Seconds(-3.14).ToChars(buf, sizeof(buf));
  std::printf("  Duration: %s\n", buf);
  now.ToChars(buf, sizeof(buf));
  std::printf("  Time:     %s\n", buf);

  return 0;
}
