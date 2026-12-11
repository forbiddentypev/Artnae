cmake_minimum_required(VERSION 3.25)

project(Artnae VERSION 0.1.0 LANGUAGES CXX)

option(ARTNAE_BUILD_TESTS "Build Artnae's self-contained tests" ON)

add_library(Artnae
    src/Core/ApplicationRunner.cpp
    src/Time/FixedStepScheduler.cpp
    src/Time/FrameTimer.cpp
)
add_library(Artnae::Artnae ALIAS Artnae)

target_compile_features(Artnae PUBLIC cxx_std_20)
target_include_directories(Artnae
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(Artnae PRIVATE /W4 /permissive-)
else()
    target_compile_options(Artnae PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(ARTNAE_BUILD_TESTS)
    enable_testing()
    add_executable(ArtnaeTests Tests/ArtnaeTests.cpp)
    target_link_libraries(ArtnaeTests PRIVATE Artnae::Artnae)
    if(MSVC)
        target_compile_options(ArtnaeTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ArtnaeTests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()
    add_test(NAME ArtnaeTests COMMAND ArtnaeTests)
endif()
