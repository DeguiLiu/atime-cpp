**中文** | [English](README.md)

# ATime - 时间库 (C++14)

仅头文件的纳秒精度时间库，重构自 Apollo Cyber RT。

[![CI](https://github.com/DeguiLiu/atime-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/DeguiLiu/atime-cpp/actions/workflows/ci.yml)
![C++](https://img.shields.io/badge/C%2B%2B-14-blue)
![License](https://img.shields.io/badge/License-Apache%202.0-yellow)
![Platform](https://img.shields.io/badge/Platform-ARM%20%7C%20x86-green)
![Header Only](https://img.shields.io/badge/Header--Only-yes-brightgreen)

## 特性

- **仅头文件**: 单文件 `atime/time.hpp`，零外部依赖
- **命名构造函数**: `Duration::Milliseconds(100)`、`Time::FromSeconds(1.5)` -- 消除单位歧义
- **用户自定义字面量**: `100_ms`、`1.5_s`、`500_us`、`50_hz`
- **constexpr**: 编译期 Duration/Time 算术，支持 `static_assert` 验证
- **std::chrono 互操作**: `FromChrono()` / `ToChrono()` / `ToTimePoint()`
- **频率控制器**: `bool Sleep()` 支持超期检测和周期统计
- **零堆格式化**: `ToChars()` 栈上输出，`ToString()` 按需开启
- **单调时钟 Rate**: 内部使用 `steady_clock`，免疫 NTP 调整
- **兼容 `-fno-exceptions`、`-fno-rtti`**

## 快速开始

### FetchContent 集成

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

### 复制头文件

将 `include/atime/time.hpp` 复制到你的项目中即可。

### 最小示例

```cpp
#include <atime/time.hpp>
#include <cstdio>

int main() {
    using namespace atime::literals;

    // 命名构造函数
    auto timeout = atime::Duration::Milliseconds(500);

    // 字面量
    auto interval = 100_ms;
    auto period = 50_hz;  // 20ms

    // constexpr 编译期计算
    constexpr auto total = 1_s + 500_ms;
    static_assert(total.ToMillisecond() == 1500, "");

    // 时间点
    auto now = atime::Time::Now();
    char buf[32];
    now.ToChars(buf, sizeof(buf));
    std::printf("Now: %s\n", buf);

    // 频率控制
    atime::Rate rate(20_hz);
    for (int i = 0; i < 5; ++i) {
        bool on_time = rate.Sleep();
        std::printf("Cycle %d: %s\n", i, on_time ? "OK" : "overrun");
    }

    return 0;
}
```

## 相对原版的改进

| 问题 | 原版 | 重构后 |
|------|------|--------|
| 单位歧义 | `Time(1000)` -- ns? us? | `Time::FromNanoseconds(1000)` |
| 无字面量 | `Duration(0.1)` | `100_ms` |
| 无编译期计算 | 仅运行时 | `constexpr auto d = 100_ms + 200_ms;` |
| 无 chrono 互操作 | 手动转换 | `Duration::FromChrono(chrono_d)` |
| Rate 返回 void | 无法检测超期 | `bool Sleep()` + CycleStats |
| Rate 用挂钟 | NTP 导致抖动 | `steady_clock`（单调时钟） |
| `high_resolution_clock` | 不保证挂钟语义 | `system_clock` 用于 Now() |
| `ToMicrosecond()` 浮点除 | 精度丢失 | 整数除法 |
| `std::cerr` 硬编码 | 嵌入式不友好 | 仅返回值 |
| `ToString()` 必须 | 堆分配 | `ToChars()` 默认，`ToString()` 可选 |
| 缺少 `ToMillisecond()` | 无 | Duration/Time 均支持 |

## 编译与测试

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
ctest --output-on-failure
./examples/atime_basic_example
./examples/atime_rate_example
```

## 相关项目

- [bt-cpp](https://gitee.com/liudegui/bt-cpp) -- C++14 行为树库
- [hsm-cpp](https://gitee.com/liudegui/hsm-cpp) -- C++14 层次状态机库
- [mccc](https://github.com/DeguiLiu/mccc) -- 无锁 MPSC 消息总线

## 许可证

Apache 2.0 (Time, Duration) + BSD (Rate, 源自 ROS)
