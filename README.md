# Artnae

Artnae is an independently developed, reusable C++ framework foundation for applications that need control over their architecture. Its practical priorities include driving and car games, while its public interfaces remain general-purpose.

Artnae is a framework, not a complete game engine. Vehicle handling, race rules, tracks, and game content belong to applications that use it. The framework is intended to provide reusable services behind a deliberate, documented API.

## Project status

**Early foundation (0.26.0).** Artnae provides a C++20 library with SDL3 windowing and input with named keyboard/gamepad action mapping, application lifecycle and timing, framework-owned math, an OpenGL renderer with perspective camera matrices and persistent indexed mesh buffers with direct decoded resource upload, a Bullet rigid-body world with reusable throttle/brake/steering vehicle dynamics, a type/property/method/enum reflection registry with metadata attributes, a lightweight hierarchical scene model, and rooted binary resource loading with shared handles and a weak cache, plus binary PPM and uncompressed BMP decoding to RGBA8. Scene objects support local transforms, cycle-checked parenting, world transforms, and subtree removal. Transform animation clips and a 48 kHz stereo PCM audio mixer with overlapping voices, listener-relative panning, and mono/stereo PCM16/float32 WAV decoding are available. The renderer submits scene objects with their composed world transforms, mesh, texture, and tint. The UI module provides stack layout, pointer button interaction, and batched alpha-blended colored-rectangle rendering; text/widgets remain in progress. The optional editor module provides a reflection-backed property inspector model. Audio decoding and spatial playback and image/model decoding remain in progress.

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

Reflection registration is explicit and uses stable names for type and enum IDs. The registry exposes copyable properties with validated typed reads and writes, enum values, and string metadata attributes on types, properties, enums, and enum values. `ObjectHandle` keeps its shared instance alive for reflected property access and method invocation.

`Scene` provides a generic tree of named objects and transforms without imposing a component system. Object IDs are local to one `Scene`; destroying an object removes its descendants. Use `GetWorldTransform` to retrieve the composed model matrix for renderer submission.

Detailed project planning notes are maintained locally and are not part of the repository.

## Build and test

Requirements: CMake 3.25 or newer, C and C++20 compilers, and the platform development packages required by SDL3. Clone with `--recurse-submodules` to retrieve SDL3.

```sh
cmake -S . -B /tmp/Artnae-build
cmake --build /tmp/Artnae-build
ctest --test-dir /tmp/Artnae-build --output-on-failure
```

The standalone build also configures `ArtnaeFoundationExample` by default. Run it with `/tmp/Artnae-build/ArtnaeFoundationExample`; set `-DARTNAE_BUILD_EXAMPLES=OFF` to omit examples.

## Integration

To use Artnae from another CMake project, add this repository with `add_subdirectory` and link your target to `Artnae::Artnae`. Create an `Artnae::Platform::Window`, then pass it and an `Artnae::Core::Application` implementation to `Artnae::Core::ApplicationRunner`.

```cpp
#include <Artnae/Core/Application.hpp>
#include <Artnae/Core/ApplicationRunner.hpp>
#include <Artnae/Math/Functions.hpp>
#include <Artnae/Physics/PhysicsWorld.hpp>
#include <Artnae/Platform/Window.hpp>
#include <Artnae/Renderer/OpenGLRenderer.hpp>

#include <iostream>
#include <array>
#include <string>

class DemoApplication final : public Artnae::Core::Application
{
public:
    DemoApplication(Artnae::Platform::Window& MainWindow, Artnae::Renderer::OpenGLRenderer& Renderer,
        Artnae::Physics::PhysicsWorld& PhysicsWorld, Artnae::Physics::RigidBodyId BodyId)
        : MainWindow(MainWindow), Renderer(Renderer), PhysicsWorld(PhysicsWorld), BodyId(BodyId)
    {
    }

    bool OnInitialize() override { return true; }

    void OnUpdate(const Artnae::Core::ApplicationFrame& Frame) override
    {
        if (Frame.Input.WasKeyPressed(Artnae::Platform::KeyCode::Escape))
        {
            MainWindow.Close();
            return;
        }

        Artnae::Physics::RigidBodyTransform BodyTransform;
        std::string ErrorMessage;
        (void)PhysicsWorld.Step(Frame.FrameDuration.Seconds, ErrorMessage);
        if (!ErrorMessage.empty() || !PhysicsWorld.GetTransform(BodyId, BodyTransform, ErrorMessage) ||
            !Renderer.Clear({0.08F, 0.10F, 0.14F, 1.0F}, ErrorMessage))
        {
            Successful = false;
            MainWindow.Close();
            return;
        }

        const std::array<Artnae::Renderer::Vertex, 3> Triangle{{
            {{-0.08F, -0.08F, 0.0F}, {0.95F, 0.65F, 0.16F, 1.0F}},
            {{0.08F, -0.08F, 0.0F}, {0.95F, 0.65F, 0.16F, 1.0F}},
            {{0.0F, 0.08F, 0.0F}, {0.95F, 0.65F, 0.16F, 1.0F}}}};
        const auto Model = Artnae::Math::CreateTransform(
            BodyTransform.Position, BodyTransform.Rotation, {1.0F, 1.0F, 1.0F});
        if (!Renderer.DrawTriangles(Triangle, Model, ErrorMessage) || !Renderer.Present(ErrorMessage))
        {
            Successful = false;
            MainWindow.Close();
        }
    }

    void OnShutdown() noexcept override {}
    [[nodiscard]] bool WasSuccessful() const noexcept { return Successful; }

private:
    Artnae::Platform::Window& MainWindow;
    Artnae::Renderer::OpenGLRenderer& Renderer;
    Artnae::Physics::PhysicsWorld& PhysicsWorld;
    Artnae::Physics::RigidBodyId BodyId;
    bool Successful = true;
};

int main()
{
    Artnae::Platform::Window MainWindow;
    Artnae::Renderer::OpenGLRenderer Renderer;
    Artnae::Physics::PhysicsWorld PhysicsWorld;
    std::string ErrorMessage;
    Artnae::Platform::WindowDescription WindowSettings;
    WindowSettings.GraphicsSurface = true;
    if (!MainWindow.Create(WindowSettings, ErrorMessage) ||
        !Renderer.Initialize(MainWindow, ErrorMessage) ||
        !PhysicsWorld.Initialize({{}, 1.0F / 60.0F, 8}, ErrorMessage))
    {
        std::cerr << ErrorMessage << '\n';
        return 1;
    }

    Artnae::Physics::RigidBodyDescription BodySettings;
    BodySettings.Shape = Artnae::Physics::CollisionShapeType::Sphere;
    BodySettings.Position = {0.0F, 0.0F, 0.0F};
    Artnae::Physics::RigidBodyId BodyId = 0;
    if (!PhysicsWorld.CreateRigidBody(BodySettings, BodyId, ErrorMessage))
    {
        std::cerr << ErrorMessage << '\n';
        return 1;
    }

    DemoApplication App(MainWindow, Renderer, PhysicsWorld, BodyId);
    const auto Result = Artnae::Core::ApplicationRunner{}.Run(App, MainWindow);
    return Result.Status == Artnae::Core::ApplicationRunStatus::Completed && App.WasSuccessful() ? 0 : 1;
}
```

This sample initializes the window, renderer, and physics world; the update callback advances physics with frame time, reads a body transform, draws a colored triangle at that transform, and presents the frame. In a production application, pass a fixed-step scheduler's accumulated fixed step to physics when tighter control over simulation cadence is needed.

`ApplicationRunner` defaults to a 60 Hz frame cap. Set `ApplicationRunSettings::TargetFrameRate` to `0.0` if a renderer provides its own pacing. Keyboard and mouse state and the available gamepad axes/buttons are exposed through `ApplicationFrame::Input`; event and input views are valid only during the update callback.

## Intended repository layout

The approved initial implementation layout is documented in the architecture specification. In brief, public headers live under `include/Artnae/`, implementations under `src/`, dependencies under `External/`, and framework tests under `Tests/`. Applications and their game content live in separate repositories.
