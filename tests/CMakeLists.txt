include(FetchContent)

set(CATCH2_VERSION v2.13.10)
FetchContent_Declare(
    Catch2
    URL https://ghfast.top/https://github.com/catchorg/Catch2/archive/refs/tags/${CATCH2_VERSION}.zip
    DOWNLOAD_EXTRACT_TIMESTAMP ON
)
FetchContent_MakeAvailable(Catch2)

find_package(Threads REQUIRED)

add_executable(atime_tests
    test_main.cpp
    test_duration.cpp
    test_time.cpp
    test_rate.cpp
    test_literals.cpp
    test_chrono.cpp
    test_edge_cases.cpp
)

target_link_libraries(atime_tests PRIVATE atime Catch2::Catch2 Threads::Threads)
target_compile_definitions(atime_tests PRIVATE ATIME_ENABLE_FORMAT)
target_compile_options(atime_tests PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

add_test(NAME atime_tests COMMAND atime_tests)
