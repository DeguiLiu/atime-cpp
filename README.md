[中文](README_zh.md) | **English**

# ATime - Time Library (C++14)

Header-only time library with nanosecond precision, refactored from Apollo Cyber RT.

[![CI](https://github.com/DeguiLiu/atime-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/DeguiLiu/atime-cpp/actions/workflows/ci.yml)
![C++](https://img.shields.io/badge/C%2B%2B-14-blue)
![License](https://img.shields.io/badge/License-Apache%202.0-yellow)
![Platform](https://img.shields.io/badge/Platform-ARM%20%7C%20x86-green)
![Header Only](https://img.shields.io/badge/Header--Only-yes-brightgreen)

## Features

- **Header-only**: Single file `atime/time.hpp`, zero external dependencies
- **Named constructors**: `Duration::Milliseconds(100)`, `Time::FromSeconds(1.5)` -- no unit ambiguity
- **User-defined literals**: `100_ms`, `1.5_s`, `500_us`, `50_hz`
- **constexpr**: Compile-time Duration/Time arithmetic with `static_assert` verification
- **std::chrono interop**: `FromChrono()` / `ToChrono()` / `ToTimePoint()`
- **Rate controller**: `bool Sleep()` with deadline tracking and cycle statistics
- **Zero-heap formatting**: `ToChars()` writes to stack buffer, `ToString()` optional via macro
- **Monotonic Rate timing**: Uses `steady_clock` internally, immune to NTP adjustments
- **`-fno-exceptions`, `-fno-rtti` compatible**

## Quick Start

### FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    atime
    GIT_REPOSITORY https://gitee.com/liudegui/atime-cpp.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(atime)
target_link_libraries(your_target PRIVATE atime)
```

### Copy Header

Copy `include/atime/time.hpp` into your project.

### Minimal Example

```cpp
#include <atime/time.hpp>
#include <cstdio>

int main() {
    using namespace atime::literals;

    // Named constructors
    auto timeout = atime::Duration::Milliseconds(500);

    // Literals
    auto interval = 100_ms;
    auto period = 50_hz;  // 20ms

    // constexpr
    constexpr auto total = 1_s + 500_ms;
    static_assert(total.ToMillisecond() == 1500, "compile-time check");

    // Time
    auto now = atime::Time::Now();
    char buf[32];
    now.ToChars(buf, sizeof(buf));
    std::printf("Now: %s\n", buf);

    // Rate controller
    atime::Rate rate(20_hz);
    for (int i = 0; i < 5; ++i) {
        bool on_time = rate.Sleep();
        std::printf("Cycle %d: %s\n", i, on_time ? "OK" : "overrun");
    }

    return 0;
}
```

## API Overview

### Duration

```cpp
// Named constructors (all constexpr)
Duration::Nanoseconds(int64_t)
Duration::Microseconds(int64_t)
Duration::Milliseconds(int64_t)
Duration::Seconds(int64_t)
Duration::Seconds(double)
Duration::Minutes(int64_t)
Duration::Zero()

// Chrono interop
Duration::FromChrono(std::chrono::duration)
d.ToChrono<std::chrono::milliseconds>()

// Accessors (all constexpr)
d.ToNanosecond()   d.ToMicrosecond()   d.ToMillisecond()   d.ToSecond()
d.IsZero()         d.IsNegative()

// Arithmetic (all constexpr)
d1 + d2    d1 - d2    -d    d * 2.5    d += d2    d *= 0.5

// Formatting
d.ToChars(buf, size)    // Stack-based, no heap
d.ToString()            // Requires ATIME_ENABLE_FORMAT

// Blocking
d.Sleep()
```

### Time

```cpp
// Named constructors (all constexpr)
Time::FromNanoseconds(uint64_t)
Time::FromMicroseconds(uint64_t)
Time::FromMilliseconds(uint64_t)
Time::FromSeconds(double)
Time::Max()    Time::Min()

// Clock sources
Time::Now()        // system_clock (wall clock)
Time::MonoTime()   // steady_clock (monotonic)
Time::SleepUntil(time)

// Accessors (all constexpr)
t.ToNanosecond()   t.ToMicrosecond()   t.ToMillisecond()   t.ToSecond()
t.IsZero()

// Arithmetic
t1 - t2 -> Duration    t + duration -> Time    t - duration -> Time
```

### Rate

```cpp
Rate rate(50_hz);              // Or Rate(Duration::Milliseconds(20))
bool on_time = rate.Sleep();   // true = met deadline, false = overrun
rate.Reset();
rate.CycleTime();              // Actual cycle duration
rate.ExpectedCycleTime();      // Configured period
rate.statistics();             // CycleStats {min, max, avg, count, overruns}
```

### Literals

```cpp
using namespace atime::literals;
100_ns    500_us    100_ms    5_s    1.5_s    2_min    50_hz
```

## Improvements over Original

| Issue | Original | Refactored |
|-------|----------|-----------|
| Unit ambiguity | `Time(1000)` -- ns? us? | `Time::FromNanoseconds(1000)` |
| No literals | `Duration(0.1)` | `100_ms` |
| No constexpr | Runtime only | `constexpr auto d = 100_ms + 200_ms;` |
| No chrono interop | Manual conversion | `Duration::FromChrono(chrono_d)` |
| Rate returns void | Can't detect overrun | `bool Sleep()` + CycleStats |
| Rate uses wall clock | NTP causes jitter | `steady_clock` (monotonic) |
| `high_resolution_clock` | May not be wall clock | `system_clock` for Now() |
| `ToMicrosecond()` float div | Precision loss | Integer division |
| `std::cerr` in Rate | Not embedded-friendly | Return value only |
| `ToString()` always | Heap allocation | `ToChars()` default, `ToString()` opt-in |
| Missing `ToMillisecond()` | N/A | Available on both Time and Duration |

## Build & Test

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
ctest --output-on-failure
./examples/atime_basic_example
./examples/atime_rate_example
```

## Related Projects

- [bt-cpp](https://gitee.com/liudegui/bt-cpp) -- C++14 behavior tree library
- [hsm-cpp](https://gitee.com/liudegui/hsm-cpp) -- C++14 hierarchical state machine library
- [mccc](https://github.com/DeguiLiu/mccc) -- Lock-free MPSC message bus

## License

Apache 2.0 (Time, Duration) + BSD (Rate, derived from ROS)
