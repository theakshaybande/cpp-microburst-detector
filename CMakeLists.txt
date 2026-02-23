cmake_minimum_required(VERSION 3.20)
project(cpp_microburst_detector VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(microburst_detector INTERFACE)
target_include_directories(
    microburst_detector
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(microburst_demo src/main.cpp)
target_link_libraries(microburst_demo PRIVATE microburst_detector)

add_executable(microburst_benchmark benchmark.cpp)
target_link_libraries(microburst_benchmark PRIVATE microburst_detector)

if (MSVC)
    target_compile_options(microburst_demo PRIVATE /O2 /W4 /permissive-)
    target_compile_options(microburst_benchmark PRIVATE /O2 /W4 /permissive-)
else()
    target_compile_options(microburst_demo PRIVATE -O3 -march=native -Wall -Wextra -Wpedantic)
    target_compile_options(microburst_benchmark PRIVATE -O3 -march=native -Wall -Wextra -Wpedantic)
endif()
