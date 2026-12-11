# Artnae

Artnae is an independently developed, reusable C++ framework foundation for applications that need control over their architecture. Its practical priorities include driving and car games, while its public interfaces remain general-purpose.

Artnae is a framework, not a complete game engine. Vehicle handling, race rules, tracks, and game content belong to applications that use it. The framework is intended to provide reusable services behind a deliberate, documented API.

## Project status

**Early foundation (0.1.0).** The repository now builds a C++20 library with an application lifecycle runner, a platform-window interface, frame timing, and a fixed-step scheduler. A small self-contained test suite covers lifecycle, timing, catch-up limits, and invalid inputs. A native window backend, input/event model, renderer, and other framework modules have not been implemented yet.

## Design direction

- C++20 and CMake
- SDL3 for initial platform and input integration
- OpenGL for the initial renderer backend
- GLM, Bullet Physics, OpenAL Soft, Assimp, and stb_image as proposed specialized dependencies
- Artnae-owned public interfaces that isolate third-party APIs
- Explicit module boundaries, predictable ownership, and offline-capable applications

These are initial proposals, not implemented or pinned dependency versions. Dependency versions, licenses, and acquisition details must be established before integration. The current foundation has no third-party dependency.

## Documentation

- [Architecture](Docs/ARCHITECTURE.md) — repository structure, module responsibilities, and dependency boundaries

Detailed project planning notes are maintained locally and are not part of the repository.

## Build and test

Requirements: CMake 3.25 or newer and a C++20 compiler.

```sh
cmake -S . -B /tmp/Artnae-build
cmake --build /tmp/Artnae-build
ctest --test-dir /tmp/Artnae-build --output-on-failure
```

## Integration

To use Artnae from another CMake project, add this repository with `add_subdirectory` and link your target to `Artnae::Artnae`. Platform backends are not available yet; consumers currently provide an implementation of `Artnae::Platform::Window`.

## Intended repository layout

The approved initial implementation layout is documented in the architecture specification. In brief, public headers live under `include/Artnae/`, implementations under `src/`, dependencies under `External/`, and framework tests under `Tests/`. Applications and their game content live in separate repositories.
