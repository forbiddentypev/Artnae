# Artnae Architecture

Artnae is a standalone C++ framework repository. It provides reusable services and interfaces to separate applications; it is not a game project or a complete game engine.

## Current status

This document describes the intended architecture and current implementation. Version 0.28.0 provides a CMake library target, SDL3-backed window and event/input layer with keyboard, mouse, gamepad hotplug/state, and named action mapping, application lifecycle runner, frame timer, fixed-step scheduler, framework-owned math API backed internally by GLM, an OpenGL renderer for vertex-colored triangles and indexed meshes with direct image/model resource upload, a validated perspective camera, a Bullet-backed rigid-body world with a reusable vehicle force/steering controller, rooted binary resource loading with shared handles, a weak cache, binary PPM/uncompressed BMP decoding, and indexed OBJ mesh loading, an explicit type/property/method/enum reflection registry with metadata attributes and lifetime-owning instance handles, a lightweight hierarchical scene model with interpolated transform animation clips and a player that applies them to scene objects, an SDL-backed multi-voice PCM audio mixer with WAV decoding and listener-relative panning orientation, reusable UI layout and button interaction primitives with alpha-blended overlay rendering, and a reflection-backed editor property inspector model. The optional `ArtnaeFoundationExample` demonstrates a small cross-module scene, animation, and input setup.

## Repository layout

The approved initial implementation structure is:

```text
Artnae/
├── CMakeLists.txt
├── include/Artnae/
│   ├── Core/       ├── Platform/   ├── Renderer/   ├── Physics/
│   ├── Math/       ├── Audio/      ├── Resources/  ├── Scene/
│   ├── Script/     ├── Animation/  ├── UI/         ├── Editor/
│   └── Time/
├── src/
│   ├── Core/       ├── Platform/   ├── Renderer/   ├── Physics/
│   ├── Math/       ├── Audio/      ├── Resources/  ├── Scene/
│   ├── Script/     ├── Animation/  ├── UI/         ├── Editor/
│   └── Time/
├── External/
└── Tests/
```

This structure is authoritative. Do not add, rename, move, or remove directories without an explicit architectural decision. Keep consuming application code and game content outside this repository.

## Public API boundary

- `include/Artnae/` holds intentional, documented public interfaces; `src/` holds implementation details.
- Public framework symbols use the `Artnae` namespace and project-owned names use PascalCase.
- Keep SDL, OpenGL, Bullet, OpenAL, and other third-party APIs within their responsible implementation modules wherever practical.
- Define ownership, lifetime, initialization, failure, and shutdown behaviour clearly.
- Add abstractions only when they provide a useful boundary, testability, or replaceability.

## Module responsibilities

| Module | Responsibility |
|---|---|
| Core | Initialization, shutdown, application lifecycle, diagnostics, and configuration foundations |
| Platform | Windowing, events, keyboard, mouse, controller, and platform integration |
| Renderer | Rendering interfaces, resources, camera support, and backend integration |
| Physics | World lifecycle, rigid bodies, collision, queries, and fixed-step integration |
| Math | Shared framework math types and utilities with explicit coordinate and unit conventions |
| Audio | Device lifecycle, sound playback, sources, listeners, and spatial audio |
| Resources | Loading interfaces, handles, ownership, caching where justified, and diagnostics |
| Scene | Scene lifecycle, object organization, transforms, and world update coordination |
| Script | Framework-owned reflection metadata, explicit registration, safe lookup, and lifetime-aware instance access |
| Animation | Reusable clip playback and evaluation, starting with transform animation where appropriate |
| UI | General-purpose widgets, layout, and interaction foundations |
| Editor | Optional generic inspection and tooling; never a required runtime dependency |
| Time | Frame timing, fixed-step scheduling, elapsed time, and performance measurement |

Vehicle behaviour, race rules, track logic, and game-specific content remain in consuming applications. Framework priorities should support driving games without assuming that every application is a car game.

## Dependency direction

Applications depend on Artnae's public API. Framework modules depend only on the interfaces and lower-level modules they need. External libraries sit behind responsible module boundaries. Avoid circular dependencies and broad global build settings.

Math and Time are low-level foundations. Script owns reflection and must not depend on Editor. Editor may use UI and Script, while runtime modules must not depend on Editor. UI can integrate with Renderer and Platform through public interfaces. Animation may use Math, Time, Scene-facing interfaces, and resource abstractions without making Scene depend on Animation implementation details.

## Initial technology proposals

C++20 and CMake are the initial language and build direction. SDL3 is proposed for platform integration, OpenGL for the initial rendering backend, GLM for mathematics, Bullet Physics for physics integration, OpenAL Soft for audio, Assimp for model import, and stb_image for image decoding. These are proposals; versions, licenses, and reproducible acquisition must be recorded before dependencies are integrated. The framework should remain usable offline and should not require a remote service.

## First implementation milestone

The first working milestone should configure and build with CMake, initialize Artnae, create and manage a window, run a controlled application loop, expose platform events and input, measure frame time, and shut down cleanly. This establishes the framework boundary without attempting to provide a complete game engine.

The current implementation provides an SDL3-backed `Platform::Window`, translated key/mouse/window/gamepad events, per-frame input state, named action bindings for keyboard keys and gamepad axes/buttons, the application lifecycle loop, frame pacing, frame timing, and fixed-step scheduling. The Math API uses column-major matrices, column vectors, right-to-left composition, right-handed view space, and OpenGL negative-one-to-one clip depth. The initial renderer supports OpenGL 3.3 Core and OpenGL ES 3.0, draws vertex-colored triangles or persistent indexed meshes with per-draw tint and optional RGBA8 textures, and accepts validated perspective-camera view-projection matrices. The physics API owns box and sphere rigid bodies behind framework IDs, applies validated forces, torques, and velocities, and steps Bullet with a fixed timestep and maximum substep count. VehicleDynamics converts normalized throttle/brake/steering inputs into bounded longitudinal force, braking, drag, lateral grip, and yaw torque; vehicle setup and game rules remain application-owned. Resources load binary files beneath a configured root and return shared immutable handles through a weak cache; P6 PPM and uncompressed 24/32-bit BMP images decode to bottom-up RGBA8 buffers suitable for OpenGL upload. OBJ files load as triangulated indexed position/UV meshes; normals, material libraries, and skeletal animation are not included yet. The Script module currently supports explicit registration of stable type and enum names, copyable properties with validated typed access, checked explicitly registered methods, enum values, string attributes on types/properties/enums/values, and `ObjectHandle` instances that retain shared ownership. The Scene module manages named objects with local transforms, cycle-checked parent relationships, composed world transforms, and subtree destruction. `Renderer::SceneRenderer` submits objects with those world transforms and their mesh/texture handles. The Animation module samples ordered transform keyframes with linear position/scale interpolation, quaternion spherical interpolation, and optional looping, and its player applies samples directly to scene objects. The Audio module decodes PCM16/float32 mono/stereo WAV data into 48 kHz stereo float clips and mixes overlapping voices with looping, per-voice position, configurable listener-relative panning, and distance attenuation. Compressed codecs and advanced spatialization remain future work. UI provides deterministic stack arrangement, pointer button state, and batched alpha-blended rectangles in top-left-origin pixel coordinates; text and complete widget styling remain future work. Its renderer restores the previous world view-projection matrix after a flush. The Editor module provides an optional reflection-backed property inspector model and is not a runtime dependency. Create renderer windows with `WindowDescription::GraphicsSurface = true`; closing a window shuts down its attached renderer before destroying the native surface. Create, poll, resize, and close windows on the application's main thread. Event spans and gamepad state views are valid during the current frame and must not be retained across polls. SDL3 is pinned at tag `release-3.4.22`, commit `4efb4a0d95e8187a77f2574d197e6843e483c5bf`; SDL uses the zlib license and its license file remains in `External/SDL3/LICENSE.txt`. GLM is pinned at tag `1.0.3`, commit `8d1fd52e5ab5590e2c81768ace50c72bae28f2ed`, under its MIT license. Bullet is pinned at tag `3.25`, commit `2c204c49e56ed15ec5fcfa71d199ab6d6570b3f5`, under its zlib license. Public entry points are under `include/Artnae/`.

## Source of detailed rules

The repository-facing architectural rules and module boundaries are maintained in this document. Detailed planning notes are maintained locally and are not part of the repository.
