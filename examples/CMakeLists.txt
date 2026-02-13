find_package(Threads REQUIRED)

add_executable(atime_basic_example basic_example.cpp)
target_link_libraries(atime_basic_example PRIVATE atime Threads::Threads)
target_compile_definitions(atime_basic_example PRIVATE ATIME_ENABLE_FORMAT)
target_compile_options(atime_basic_example PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

add_executable(atime_rate_example rate_example.cpp)
target_link_libraries(atime_rate_example PRIVATE atime Threads::Threads)
target_compile_options(atime_rate_example PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)
