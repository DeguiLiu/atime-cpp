# ATime 设计文档

## 1. 概述

ATime 是从 Apollo Cyber RT 时间库重构而来的 C++14 header-only 库，提供纳秒精度的 Duration、Time 和 Rate 三个核心类型。重构目标是消除原版 API 中的设计缺陷，同时保持嵌入式环境（ARM-Linux）的适用性。

### 1.1 设计原则

- **零歧义**: 所有构造通过命名工厂方法，杜绝 `Time(1000)` 是 ns 还是 us 的困惑
- **零堆分配**: 热路径不分配堆内存，`ToChars()` 替代 `ToString()`
- **编译期验证**: 利用 C++14 relaxed constexpr 实现编译期算术和 `static_assert`
- **单调时钟保障**: Rate 内部使用 `steady_clock`，免疫 NTP 调整
- **最小依赖**: 仅标准库头文件（`<chrono>`, `<thread>`, `<cstdint>` 等）

### 1.2 文件结构

```
apollo-cyber-time/
├── include/atime/
│   └── time.hpp              # 单头文件 (~620 行)
├── tests/
│   ├── CMakeLists.txt        # Catch2 v2.13.10 (FetchContent)
│   ├── test_main.cpp         # Catch2 入口
│   ├── test_duration.cpp     # Duration 测试
│   ├── test_time.cpp         # Time 测试
│   ├── test_rate.cpp         # Rate 测试
│   ├── test_literals.cpp     # 字面量测试
│   ├── test_chrono.cpp       # chrono 互操作测试
│   └── test_edge_cases.cpp   # 边界条件测试
├── examples/
│   ├── CMakeLists.txt
│   ├── basic_example.cpp     # 基本用法演示
│   └── rate_example.cpp      # 频率控制演示
├── docs/
│   └── design_zh.md          # 本文档
├── CMakeLists.txt            # 顶层 CMake (INTERFACE library)
├── README.md
├── README_zh.md
├── LICENSE                   # Apache 2.0 + BSD
└── .gitignore
```

## 2. 原版问题分析

下表列出原版 Apollo Cyber RT 时间库的主要问题：

| # | 问题 | 原版代码位置 | 影响 |
|---|------|-------------|------|
| 1 | `Time(uint64_t)` 构造函数，调用侧看不出单位 | `cyber_time.h` | 用户需记忆：整数=纳秒，浮点=秒 |
| 2 | `Duration(int64_t)` 同样有歧义 | `cyber_duration.h` | 同上 |
| 3 | `Time::Now()` 使用 `high_resolution_clock` | `cyber_time.cc:57` | 不保证 wall clock 语义，`ToString()` 可能出错 |
| 4 | Rate 用 `Time::Now()` (wall clock) 计时 | `cyber_rate.cc:74` | NTP 跳变导致 Sleep 异常 |
| 5 | `Rate::Sleep()` 返回 void | `cyber_rate.cc:100` | 无法检测周期是否超期 |
| 6 | `std::cerr` 硬编码输出 | `cyber_rate.cc:78,93` | 嵌入式无标准输出 |
| 7 | `ToMicrosecond()` 使用浮点除法 | `cyber_time.cc:85` | 精度丢失，double 有效位仅 15-17 位 |
| 8 | `ToString()` 使用 stringstream | `cyber_time.cc:88-109` | 堆分配，热路径不友好 |
| 9 | 无 `std::chrono` 互操作 | 全局 | 与标准库交互需手动转换 |
| 10 | 无 `constexpr` | 全局 | 无法编译期计算超时常量 |
| 11 | 缺少 `ToMillisecond()` | Duration/Time | 最常用单位之一，却缺失 |

## 3. 核心类型设计

### 3.1 Duration

```
内部表示: int64_t nanoseconds_
范围: [-292 年, +292 年]
```

#### 3.1.1 命名构造函数

```cpp
static constexpr Duration Nanoseconds(int64_t ns);
static constexpr Duration Microseconds(int64_t us);
static constexpr Duration Milliseconds(int64_t ms);
static constexpr Duration Seconds(int64_t s);
static constexpr Duration Seconds(double s);
static constexpr Duration Minutes(int64_t m);
static constexpr Duration Zero();
```

所有工厂方法均为 `constexpr`，支持编译期构造：

```cpp
constexpr auto timeout = Duration::Milliseconds(100);
static_assert(timeout.ToNanosecond() == 100000000LL, "");
```

默认构造函数 `Duration()` 为 public constexpr，初始化为零值。原始构造函数 `Duration(int64_t)` 为 private。

#### 3.1.2 整数访问器

```cpp
constexpr int64_t ToNanosecond() const;   // 无损
constexpr int64_t ToMicrosecond() const;  // 整数除法截断
constexpr int64_t ToMillisecond() const;  // 整数除法截断
constexpr double  ToSecond() const;       // 浮点转换
constexpr bool    IsZero() const;
constexpr bool    IsNegative() const;
```

关键改进：`ToMicrosecond()` 使用整数除法 `nanoseconds_ / 1000LL`，而非原版的浮点除法。

#### 3.1.3 格式化策略

两层格式化设计，平衡嵌入式和桌面需求：

| 方法 | 堆分配 | 条件编译 | 格式 |
|------|--------|---------|------|
| `ToChars(buf, size)` | 无 | 始终可用 | `"0.100000000"` |
| `ToString()` | 有 | `ATIME_ENABLE_FORMAT` | 同上但返回 `std::string` |
| `operator<<` | 有 | `ATIME_ENABLE_FORMAT` | `"0.100000000s"` |

#### 3.1.4 chrono 互操作

```cpp
// 从 chrono 创建
auto d = Duration::FromChrono(std::chrono::milliseconds(100));

// 转为 chrono
auto chrono_ms = d.ToChrono<std::chrono::milliseconds>();
```

`FromChrono()` 接受任意 `std::chrono::duration<Rep, Period>` 类型，内部通过 `duration_cast<nanoseconds>` 转换。

### 3.2 Time

```
内部表示: uint64_t nanoseconds_
范围: [0, ~584 年]
```

#### 3.2.1 时钟源修正

原版的 `Time::Now()` 使用 `high_resolution_clock`，标准并不保证其为 wall clock：

```
原版:  high_resolution_clock -> 可能是 steady_clock (GCC) 或 system_clock (MSVC)
重构:  Now()      -> system_clock  (wall clock, 与 ToString() 语义匹配)
       MonoTime() -> steady_clock  (单调时钟, 用于间隔测量)
```

#### 3.2.2 命名构造函数

```cpp
static constexpr Time FromNanoseconds(uint64_t ns);
static constexpr Time FromMicroseconds(uint64_t us);
static constexpr Time FromMilliseconds(uint64_t ms);
static constexpr Time FromSeconds(double s);
static constexpr Time Max();   // UINT64_MAX
static constexpr Time Min();   // 0
```

#### 3.2.3 算术规则

```
Time  - Time     = Duration  (有符号差值)
Time  + Duration = Time
Time  - Duration = Time
```

`Time - Time` 结果为有符号 Duration，正确表达时间先后关系。

### 3.3 CycleStats

```cpp
struct CycleStats {
    int64_t  min_ns;         // 最短周期 (初始: INT64_MAX)
    int64_t  max_ns;         // 最长周期 (初始: 0)
    int64_t  sum_ns;         // 累计周期时间
    uint32_t count;          // 周期计数
    uint32_t overrun_count;  // 超期计数

    Duration Average() const;  // sum_ns / count
    Duration Min() const;
    Duration Max() const;
};
```

纯数据结构 + 便捷访问器。`Average()` 对 count==0 返回 `Duration::Zero()`，避免除零。

### 3.4 Rate

#### 3.4.1 核心改进

```
原版:
  Rate::Sleep() -> void
  计时: Time::Now() (wall clock)
  超期: std::cerr 输出

重构:
  Rate::Sleep() -> bool (false = 超期)
  计时: Time::MonoTime() (steady_clock)
  超期: 返回值 + CycleStats 统计
```

#### 3.4.2 Sleep 算法

```
Sleep():
  1. expected_end = start_ + expected_cycle_time_
  2. actual_end = MonoTime()
  3. sleep_time = expected_end - actual_end
  4. 更新 CycleStats (min/max/sum/count)
  5. 设置 start_ = expected_end (用于下一周期基准)
  6. if sleep_time <= 0:
       overrun_count++
       if 落后超过一个完整周期: 重置 start_ = actual_end
       return false
  7. sleep_until(now + sleep_time)
  8. return true
```

关键设计：步骤 5 中 `start_ = expected_end` 而非 `actual_end`，保证长期频率准确性。仅在严重落后（超过一整个周期）时才重置基准。

#### 3.4.3 使用模式

```cpp
using namespace atime::literals;
atime::Rate rate(50_hz);  // 20ms 周期

while (running) {
    DoWork();
    bool on_time = rate.Sleep();
    if (!on_time) HandleOverrun();
}

const auto& stats = rate.statistics();
// stats.count, stats.overrun_count, stats.Average(), stats.Min(), stats.Max()
```

### 3.5 用户自定义字面量

```cpp
namespace atime::literals {
    constexpr Duration operator"" _ns(unsigned long long);   // 纳秒
    constexpr Duration operator"" _us(unsigned long long);   // 微秒
    constexpr Duration operator"" _ms(unsigned long long);   // 毫秒
    constexpr Duration operator"" _s(unsigned long long);    // 秒 (整数)
    constexpr Duration operator"" _s(long double);           // 秒 (浮点)
    constexpr Duration operator"" _min(unsigned long long);  // 分钟
    constexpr Duration operator"" _hz(unsigned long long);   // 频率 -> 周期
}
```

`_hz` 字面量返回周期 Duration：`50_hz` = `Duration::Nanoseconds(1000000000 / 50)` = 20ms。

所有字面量操作符调用公开的命名工厂方法，无需 friend 声明。

## 4. 条件编译

| 宏 | 效果 | 额外头文件 |
|----|------|-----------|
| 默认（无宏） | 仅 `ToChars()` 可用 | `<chrono>`, `<thread>`, `<cstdint>`, `<cstdio>`, `<climits>` |
| `ATIME_ENABLE_FORMAT` | 启用 `ToString()`、`operator<<` | + `<string>`, `<sstream>`, `<iomanip>`, `<ctime>` |

嵌入式场景下不定义 `ATIME_ENABLE_FORMAT`，避免引入 iostream 和 string 的代码膨胀。

## 5. 测试矩阵

| 测试文件 | 覆盖范围 | 测试用例数 |
|---------|---------|-----------|
| `test_duration.cpp` | 命名构造、constexpr、算术、比较、负值、ToChars | ~10 |
| `test_time.cpp` | 命名构造、constexpr、Now/MonoTime、算术、比较、ToChars | ~10 |
| `test_rate.cpp` | 构造、Sleep 返回值、统计、超期检测、Reset | ~8 |
| `test_literals.cpp` | 所有字面量类型、constexpr、算术 | ~12 |
| `test_chrono.cpp` | FromChrono、ToChrono、往返精度、截断、ToTimePoint | ~9 |
| `test_edge_cases.cpp` | 零值、双重取反、大数值、缓冲区安全、整除截断 | ~9 |
| **合计** | | **58 test cases, 140 assertions** |

## 6. 与原版 API 对照

### 6.1 Duration

| 原版 | 重构后 | 说明 |
|------|--------|------|
| `Duration(int64_t)` | `Duration::Nanoseconds(n)` | 单位明确 |
| `Duration(double)` | `Duration::Seconds(1.5)` | 单位明确 |
| 无 | `Duration::Milliseconds(100)` | 新增常用单位 |
| `duration.ToNanosecond()` | `duration.ToNanosecond()` | 不变 |
| `duration.ToMicrosecond()` (浮点除) | `duration.ToMicrosecond()` (整数除) | 修正精度 |
| 无 | `duration.ToMillisecond()` | 新增 |
| 无 | `duration.ToChars(buf, size)` | 零堆格式化 |
| 无 | `Duration::FromChrono(chrono_d)` | chrono 互操作 |
| 无 | `100_ms`, `1.5_s` | 字面量 |

### 6.2 Time

| 原版 | 重构后 | 说明 |
|------|--------|------|
| `Time(uint64_t)` | `Time::FromNanoseconds(n)` | 单位明确 |
| `Time(double)` | `Time::FromSeconds(1.5)` | 单位明确 |
| `Time::Now()` (high_resolution) | `Time::Now()` (system_clock) | 修正时钟源 |
| `Time::MonoTime()` | `Time::MonoTime()` | 不变 |
| `time.ToString()` | `time.ToChars(buf, size)` | 零堆，默认可用 |
| 无 | `time.ToString()` (可选) | 需 `ATIME_ENABLE_FORMAT` |
| 无 | `time.ToTimePoint<Clock>()` | chrono 互操作 |

### 6.3 Rate

| 原版 | 重构后 | 说明 |
|------|--------|------|
| `Rate::Sleep()` -> void | `Rate::Sleep()` -> bool | 超期检测 |
| `std::cerr << "overrun"` | 无输出，仅返回值 | 嵌入式友好 |
| wall clock 计时 | steady_clock | 免疫 NTP |
| 无统计 | `statistics()` -> CycleStats | min/max/avg/overrun |
| 无 | `Rate(50_hz)` | 字面量构造 |

## 7. 集成方式

### 7.1 CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    atime
    GIT_REPOSITORY https://gitee.com/liudegui/apollo-cyber-time.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(atime)
target_link_libraries(your_target PRIVATE atime)
```

### 7.2 直接复制

将 `include/atime/time.hpp` 复制到项目 include 路径即可。需确保编译标准 >= C++14。

### 7.3 编译选项

```cmake
# 嵌入式最小配置
target_compile_options(your_target PRIVATE -fno-exceptions -fno-rtti)

# 启用格式化（桌面/调试用）
target_compile_definitions(your_target PRIVATE ATIME_ENABLE_FORMAT)
```
