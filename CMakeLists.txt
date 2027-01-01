cmake_minimum_required(VERSION 3.16)
project(segitiga_terbang C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# raylib diunduh dan di-build otomatis, tidak perlu instal manual.
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
FetchContent_MakeAvailable(raylib)

add_executable(segitiga_terbang main.cpp)
target_link_libraries(segitiga_terbang PRIVATE raylib)

enable_testing()
add_executable(tes_permainan tes.cpp)
add_test(NAME tes_permainan COMMAND tes_permainan)
