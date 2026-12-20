# Apricus Engine

A real-time rendering engine built from scratch, written in C++23 on top of Vulkan 1.3.

Apricus Engine is a personal project to learn how a modern renderer is put together. It is not a full game engine as yet.

## Features

**Renderer (Vulkan 1.3)**
- Dynamic rendering (no render passes or framebuffers)
- Depth buffering
- Up to 8x MSAA with optional sample shading
- GPU memory managed with Vulkan Memory Allocator (VMA)
- Push constants for per-object material data
- Optional validation layers

**Assets**
- glTF and OBJ model loading (tinygltf, tinyobjloader)
- KTX2 texture loading with mip levels (libktx)
- PNG/JPG loading (SDL3_image), with mipmapped sampling

**Shading**
- Shaders written in [Slang](https://shader-slang.org/) and compiled to SPIR-V at build time through CMake

**Platform**
- Windowing and input through SDL3

## Building

### Requirements

- A GPU and driver with Vulkan 1.3 support
- CMake 3.21 or newer and Ninja
- A C++23 compiler (the provided presets use MSVC)
- [Vulkan SDK](https://vulkan.lunarg.com/)
- [vcpkg](https://github.com/microsoft/vcpkg), with the `VCPKG_ROOT` environment variable set
- `slangc` (the Slang compiler) available on your `PATH`. The Vulkan SDK ships with it in recent versions; otherwise install it from the Slang releases page.

Dependencies (SDL3, SDL3_image, glm, KTX, tinyobjloader, tinygltf) are installed automatically by vcpkg through `vcpkg.json`.

### Windows

From a Visual Studio x64 developer prompt:

```
cmake --preset win64-dbg
cmake --build --preset win64-dbg
```

Use `win64-rel` for an optimized build. The demo executable and its assets are placed under `out/build/<preset>/bin/test/`.

The provided presets target Windows only. Other platforms need their own preset or manual configuration.

## Running the demo

Run `test.exe` from the output folder. The scene is chosen in `test/src/test.cpp` (`Test::init`), which has several example setups (triangle, rectangle, cube, textured model, multiple objects, PBR spheres) that you can switch between by editing which `init...()` call is active.

## Dependencies

SDL3, SDL3_image, glm, libktx, tinyobjloader, tinygltf, Vulkan Memory Allocator, Slang.

## Status and roadmap

Apricus Engine is under active development. Current work is focused on the renderer foundations.

## License

MIT (see `LICENSE`).
