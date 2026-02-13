cmake_minimum_required(VERSION 3.14)
project(atime VERSION 1.0.0 LANGUAGES CXX)

# Header-only library
add_library(atime INTERFACE)
target_include_directories(atime INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(atime INTERFACE cxx_std_14)

# Options
option(ATIME_BUILD_TESTS "Build tests" ON)
option(ATIME_BUILD_EXAMPLES "Build examples" ON)

if(ATIME_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(ATIME_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Install
include(GNUInstallDirs)
install(TARGETS atime EXPORT atimeTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT atimeTargets
    FILE atimeConfig.cmake
    NAMESPACE atime::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/atime
)
