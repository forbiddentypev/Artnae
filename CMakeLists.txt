cmake_minimum_required(VERSION 3.25)

project(Artnae VERSION 0.28.0 LANGUAGES C CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(ARTNAE_BUILD_TESTS_DEFAULT ON)
else()
    set(ARTNAE_BUILD_TESTS_DEFAULT OFF)
endif()
option(ARTNAE_BUILD_TESTS "Build Artnae's self-contained tests" ${ARTNAE_BUILD_TESTS_DEFAULT})
option(ARTNAE_BUILD_EXAMPLES "Build Artnae's small integration examples" ${ARTNAE_BUILD_TESTS_DEFAULT})

set(GLM_BUILD_LIBRARY OFF CACHE BOOL "Build GLM's optional compiled library")
set(GLM_BUILD_TESTS OFF CACHE BOOL "Build GLM's own tests")
set(GLM_BUILD_INSTALL OFF CACHE BOOL "Install GLM separately from Artnae")
add_subdirectory(External/GLM EXCLUDE_FROM_ALL)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build Bullet's required libraries as static libraries")
set(BUILD_BULLET3 OFF CACHE BOOL "Disable Bullet 3 GPU compute modules")
set(BUILD_PYBULLET OFF CACHE BOOL "Disable Bullet Python bindings")
set(BUILD_CPU_DEMOS OFF CACHE BOOL "Disable Bullet demos")
set(BUILD_OPENGL3_DEMOS OFF CACHE BOOL "Disable Bullet OpenGL demos")
set(BUILD_BULLET2_DEMOS OFF CACHE BOOL "Disable Bullet demos")
set(BUILD_EXTRAS OFF CACHE BOOL "Disable Bullet optional extras")
set(BUILD_UNIT_TESTS OFF CACHE BOOL "Disable Bullet's upstream tests")
set(INSTALL_LIBS OFF CACHE BOOL "Do not install Bullet separately from Artnae")
set(INSTALL_CMAKE_FILES OFF CACHE BOOL "Do not install Bullet CMake files separately from Artnae")
set(USE_GRAPHICAL_BENCHMARK OFF CACHE BOOL "Disable Bullet graphical benchmarks")
add_subdirectory(External/Bullet EXCLUDE_FROM_ALL)

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "Disable Assimp's upstream tests")
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "Disable Assimp command-line tools")
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "Disable Assimp samples")
set(ASSIMP_BUILD_USE_CCACHE OFF CACHE BOOL "Build Assimp directly without ccache" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "Do not install Assimp separately from Artnae")
set(ASSIMP_NO_EXPORT ON CACHE BOOL "Disable unused model exporters")
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "Build only selected model importers")
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "Enable OBJ importing")
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "Enable FBX importing")
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "Enable glTF importing")
set(ASSIMP_BUILD_PLY_IMPORTER ON CACHE BOOL "Enable PLY importing")
set(ASSIMP_BUILD_STL_IMPORTER ON CACHE BOOL "Enable STL importing")
add_subdirectory(External/Assimp EXCLUDE_FROM_ALL)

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
    src/Animation/TransformClip.cpp
    src/Animation/TransformPlayer.cpp
    src/Audio/AudioPlayer.cpp
    src/Core/ApplicationRunner.cpp
    src/Editor/PropertyInspector.cpp
    src/Math/Math.cpp
    src/Physics/PhysicsWorld.cpp
    src/Physics/VehicleDynamics.cpp
    src/Platform/EventQueue.cpp
    src/Platform/ActionMap.cpp
    src/Platform/InputState.cpp
    src/Platform/Window.cpp
    src/Renderer/OpenGLRenderer.cpp
    src/Renderer/Camera.cpp
    src/Renderer/SceneRenderer.cpp
    src/Resources/ResourceManager.cpp
    src/Resources/AssimpModelImporter.cpp
    src/Resources/StbImageDecoder.cpp
    src/Scene/Scene.cpp
    src/Script/TypeRegistry.cpp
    src/Time/FixedStepScheduler.cpp
    src/Time/FrameTimer.cpp
    src/UI/ButtonInteraction.cpp
    src/UI/Layout.cpp
    src/UI/Renderer.cpp
)
add_library(Artnae::Artnae ALIAS Artnae)

if(ARTNAE_BUILD_EXAMPLES)
    add_executable(ArtnaeFoundationExample Examples/FoundationExample.cpp)
    target_link_libraries(ArtnaeFoundationExample PRIVATE Artnae::Artnae)
endif()

target_compile_features(Artnae PUBLIC cxx_std_20)
target_include_directories(Artnae
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(Artnae PRIVATE SDL3::SDL3 glm::glm-header-only BulletDynamics BulletCollision LinearMath assimp)
target_include_directories(Artnae SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/External/GLM)
target_include_directories(Artnae SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/External/Bullet/src)
target_include_directories(Artnae SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/External/stb)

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
    set_tests_properties(ArtnaeTests PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")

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
