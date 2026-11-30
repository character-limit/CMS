cmake_minimum_required(VERSION 4.2)
project(CMS)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# GoogleTest requires at least C++17
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_SOURCES
        Component.cpp
        Component.h
        Format.cpp
        Format.h
        Status.cpp
        Status.h
        EngineComponent.cpp
        EngineComponent.h
        LandingGearComponent.cpp
        LandingGearComponent.h
        HydraulicPump.cpp
        HydraulicPump.h
        ComponentMonitor.cpp
        ComponentMonitor.h
        Parser.cpp
        Parser.h
        CommandLineInterface.cpp
        CommandLineInterface.h
        Range.cpp
        Range.h)

add_executable(CMS main.cpp ${CORE_SOURCES}
        Range.cpp
        Range.h)

include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(tests Tests/tests.cpp ${CORE_SOURCES}
        Range.cpp
        Range.h)
target_include_directories(tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tests GTest::gtest_main)

add_executable(benchmark Benchmark/benchmark.cpp ${CORE_SOURCES})

include(GoogleTest)
gtest_discover_tests(tests)

if (MINGW)
    target_link_options(CMS PRIVATE -static)
    target_link_options(tests PRIVATE -static)
    target_link_options(benchmark PRIVATE -static)
endif()