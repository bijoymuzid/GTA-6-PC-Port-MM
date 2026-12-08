cmake_minimum_required(VERSION 3.21)
project(Drop100K LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Paths inside the ViceHook SDK zip (Task 1): headers and import library.
set(VICEHOOK_INC "${CMAKE_SOURCE_DIR}/SDK/SDK/inc")
set(VICEHOOK_LIB "${CMAKE_SOURCE_DIR}/SDK/SDK/lib/ViceHook.lib")

# The plugin (.asi). MONEY_MOD_GAME turns on the game access layer in wallet.cpp.
add_library(Drop100K SHARED src/main.cpp src/wallet.cpp src/menu.cpp src/spawn.cpp)
set_target_properties(Drop100K PROPERTIES OUTPUT_NAME "Drop100K" SUFFIX ".asi")
target_compile_definitions(Drop100K PRIVATE MONEY_MOD_GAME=1)
target_include_directories(Drop100K PRIVATE "${VICEHOOK_INC}")
target_link_libraries(Drop100K PRIVATE "${VICEHOOK_LIB}" psapi)   # psapi: EnumProcessModules
target_compile_options(Drop100K PRIVATE /utf-8 /W4)

# Offline tests of the pure functions (no SDK, no game).
add_executable(money_tests tests/wallet_tests.cpp src/wallet.cpp src/menu.cpp)
target_include_directories(money_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_options(money_tests PRIVATE /utf-8 /W4)
