cmake_minimum_required(VERSION 3.25)

project(Artnae VERSION 0.4.0 LANGUAGES C CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(ARTNAE_BUILD_TESTS_DEFAULT ON)
else()
    set(ARTNAE_BUILD_TESTS_DEFAULT OFF)
endif()
option(ARTNAE_BUILD_TESTS "Build Artnae's self-contained tests" ${ARTNAE_BUILD_TESTS_DEFAULT})

set(GLM_BUILD_LIBRARY OFF CACHE BOOL "Build GLM's optional compiled library")
set(GLM_BUILD_TESTS OFF CACHE BOOL "Build GLM's own tests")
set(GLM_BUILD_INSTALL OFF CACHE BOOL "Install GLM separately from Artnae")
add_subdirectory(External/GLM EXCLUDE_FROM_ALL)

set(SDL_SHARED OFF CACHE BOOL "Build SDL3 as a shared library")
set(SDL_STATIC ON CACHE BOOL "Build SDL3 as a static library")
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Build the SDL3 test support library")
set(SDL_TESTS OFF CACHE BOOL "Build SDL3 tests")
set(SDL_EXAMPLES OFF CACHE BOOL "Build SDL3 examples")
set(SDL_INSTALL OFF CACHE BOOL "Install SDL3 separately from Artnae")
set(SDL_X11_XCURSOR OFF CACHE BOOL "Build SDL3 without Xcursor integration")
set(SDL_X11_XDBE OFF CACHE BOOL "Build SDL3 without Xdbe integration")
set(SDL_X11_XINPUT OFF CACHE BOOL "Build SDL3 without XInput integration")
set(SDL_X11_XFIXES OFF CACHE BOOL "Build SDL3 without XFixes integration")
set(SDL_X11_XRANDR OFF CACHE BOOL "Build SDL3 without XRandR integration")
set(SDL_X11_XSCRNSAVER OFF CACHE BOOL "Build SDL3 without XScreenSaver integration")
set(SDL_X11_XSHAPE OFF CACHE BOOL "Build SDL3 without XShape integration")
set(SDL_X11_XSYNC OFF CACHE BOOL "Build SDL3 without XSync integration")
set(SDL_X11_XTEST OFF CACHE BOOL "Build SDL3 without XTest integration")
add_subdirectory(External/SDL3 EXCLUDE_FROM_ALL)

add_library(Artnae STATIC
    src/Core/ApplicationRunner.cpp
    src/Math/Math.cpp
    src/Platform/EventQueue.cpp
    src/Platform/InputState.cpp
    src/Platform/Window.cpp
    src/Renderer/OpenGLRenderer.cpp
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
target_link_libraries(Artnae PRIVATE SDL3::SDL3 glm::glm-header-only)
target_include_directories(Artnae SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/External/GLM)

if(MSVC)
    target_compile_options(Artnae PRIVATE /W4 /permissive-)
else()
    target_compile_options(Artnae PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(ARTNAE_BUILD_TESTS)
    enable_testing()
    add_executable(ArtnaeTests Tests/ArtnaeTests.cpp)
    target_link_libraries(ArtnaeTests PRIVATE Artnae::Artnae SDL3::SDL3)
    if(MSVC)
        target_compile_options(ArtnaeTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ArtnaeTests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()
    add_test(NAME ArtnaeTests COMMAND ArtnaeTests)
    set_tests_properties(ArtnaeTests PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")

    add_executable(ArtnaeRendererTests Tests/RendererTests.cpp)
    target_link_libraries(ArtnaeRendererTests PRIVATE Artnae::Artnae)
    if(MSVC)
        target_compile_options(ArtnaeRendererTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ArtnaeRendererTests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()
    add_test(NAME ArtnaeRendererTests COMMAND ArtnaeRendererTests)
    set_tests_properties(ArtnaeRendererTests PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=offscreen;LIBGL_ALWAYS_SOFTWARE=1")
endif()
