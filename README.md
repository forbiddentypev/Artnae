# Artnae

Artnae is an independently developed, reusable C++ framework foundation for applications that need control over their architecture. Its practical priorities include driving and car games, while its public interfaces remain general-purpose.

Artnae is a framework, not a complete game engine. Vehicle handling, race rules, tracks, and game content belong to applications that use it. The framework is intended to provide reusable services behind a deliberate, documented API.

## Project status

**Early foundation (0.5.0).** Artnae provides a C++20 library with SDL3 windowing and input, application lifecycle and timing, framework-owned math types, an OpenGL renderer for vertex-colored triangles, and a Bullet-backed rigid-body world with box and sphere shapes. Physics simulation uses a bounded fixed timestep. Resource loading, audio, scene organization, and other planned modules remain in progress.

## Design direction

- C++20 and CMake
- SDL3 3.4.22 for the initial platform and input integration
- OpenGL 3.3 Core / OpenGL ES 3.0 for the initial renderer backend
- GLM 1.0.3 for the internal math implementation and Bullet Physics 3.25 for rigid-body simulation
- OpenAL Soft, Assimp, and stb_image remain proposed dependencies
- Artnae-owned public interfaces that isolate third-party APIs
- Explicit module boundaries, predictable ownership, and offline-capable applications

SDL3 is pinned as a submodule at the `release-3.4.22` tag (commit `4efb4a0d95e8187a77f2574d197e6843e483c5bf`) and retains its upstream zlib license. GLM is pinned at tag `1.0.3` (commit `8d1fd52e5ab5590e2c81768ace50c72bae28f2ed`); Artnae uses its MIT license. Bullet is pinned at tag `3.25` (commit `2c204c49e56ed15ec5fcfa71d199ab6d6570b3f5`) and retains its upstream zlib license. Bullet examples, extras, Python bindings, and upstream tests are disabled in Artnae's build. OpenAL Soft, Assimp, and stb_image remain proposals.

## Documentation

- [Architecture](Docs/ARCHITECTURE.md) — repository structure, module responsibilities, and dependency boundaries

Math uses column-major matrices, column vectors, right-to-left transform composition, a right-handed view space, and OpenGL's negative-one-to-one clip depth. Renderer windows must be created with `WindowDescription::GraphicsSurface = true`; closing the window shuts down its attached renderer. Physics accepts Artnae math values and owns collision shapes and rigid bodies through IDs; its `Step` call applies the configured fixed step and maximum substep count. OpenGL, Bullet, and SDL types stay inside their implementation modules.

Detailed project planning notes are maintained locally and are not part of the repository.

## Build and test

Requirements: CMake 3.25 or newer, C and C++20 compilers, and the platform development packages required by SDL3. Clone with `--recurse-submodules` to retrieve SDL3.

```sh
cmake -S . -B /tmp/Artnae-build
cmake --build /tmp/Artnae-build
ctest --test-dir /tmp/Artnae-build --output-on-failure
```

## Integration

To use Artnae from another CMake project, add this repository with `add_subdirectory` and link your target to `Artnae::Artnae`. Create an `Artnae::Platform::Window`, then pass it and an `Artnae::Core::Application` implementation to `Artnae::Core::ApplicationRunner`.

```cpp
#include <Artnae/Core/Application.hpp>
#include <Artnae/Core/ApplicationRunner.hpp>
#include <Artnae/Platform/Window.hpp>

#include <iostream>
#include <string>

class DemoApplication final : public Artnae::Core::Application
{
public:
    explicit DemoApplication(Artnae::Platform::Window& MainWindow)
        : MainWindow(MainWindow)
    {
    }

    bool OnInitialize() override { return true; }

    void OnUpdate(const Artnae::Core::ApplicationFrame& Frame) override
    {
        if (Frame.Input.WasKeyPressed(Artnae::Platform::KeyCode::Escape))
        {
            MainWindow.Close();
        }
    }

    void OnShutdown() noexcept override {}

private:
    Artnae::Platform::Window& MainWindow;
};

int main()
{
    Artnae::Platform::Window MainWindow;
    std::string ErrorMessage;
    if (!MainWindow.Create({}, ErrorMessage))
    {
        std::cerr << ErrorMessage << '\n';
        return 1;
    }

    DemoApplication App(MainWindow);
    const auto Result = Artnae::Core::ApplicationRunner{}.Run(App, MainWindow);
    return Result.Status == Artnae::Core::ApplicationRunStatus::Completed ? 0 : 1;
}
```

`ApplicationRunner` defaults to a 60 Hz frame cap. Set `ApplicationRunSettings::TargetFrameRate` to `0.0` if a renderer provides its own pacing. Keyboard and mouse state and the available gamepad axes/buttons are exposed through `ApplicationFrame::Input`; event and input views are valid only during the update callback.

## Intended repository layout

The approved initial implementation layout is documented in the architecture specification. In brief, public headers live under `include/Artnae/`, implementations under `src/`, dependencies under `External/`, and framework tests under `Tests/`. Applications and their game content live in separate repositories.
