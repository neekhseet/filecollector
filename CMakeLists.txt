cmake_minimum_required(VERSION 3.14)
project(FileCollector CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(main main.cpp)

add_executable(tests tests.cpp)
target_compile_options(tests PRIVATE -fsanitize=address -g)
target_link_options(tests PRIVATE -fsanitize=address)
target_link_libraries(tests GTest::gtest_main)

enable_testing()
include(GoogleTest)
gtest_discover_tests(tests)