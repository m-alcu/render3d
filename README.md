# render3d

A small **software 3D rendering library**: a CPU rasterizer that turns a scene of
meshes, materials and lights into a 32-bit ARGB pixel buffer. No GPU, no OpenGL,
no SDL, no windowing — and **no file I/O**. You feed it geometry and textures that
*you* have already loaded into memory, and it hands you back pixels.

It was extracted from a larger demo application ([3DEngine](https://github.com/)) so the
renderer could be reused independently. All public types live in the `render3d::`
namespace (the math helpers keep their own `slib::` / `smath::` namespaces).

## Features

- Scanline rasterizer with z-buffering and Sutherland–Hodgman clipping
- Pluggable **Effects** (shading models): Flat, Gouraud, Phong / Blinn-Phong,
  and textured variants, plus an environment-map effect
- Multiple dynamic lights (directional / point / spot) with attenuation
- Shadow mapping, including omnidirectional cubemap shadows for point lights, with PCF
- A small **ECS** (entity / component / system) for scene composition
- Cubemap skybox and equirectangular HDR backgrounds (data injected by the caller)
- Pure compute: the library never touches the filesystem

## Design: no file I/O

The renderer operates only on in-memory data. Anything that comes from disk —
OBJ meshes, PNG textures, `.hdr` panoramas, skybox faces — is loaded by the
*application* and injected:

- `render3d::Texture` is a sampler over an RGBA8 pixel buffer. Construct it with
  `Texture{width, height, std::vector<unsigned char>}`; it does not read files.
- `render3d::CubeMap` is populated via `setFaces(std::array<Texture,6>)`.
- `render3d::Material` holds already-loaded `Texture` maps.
- Backgrounds (`Skybox`, `HdrPanorama`, `Imagepng`, `Twister`) take their image
  data through constructors.

This keeps the library dependency-free and easy to embed; image/model decoding is
the caller's choice (e.g. stb_image, tinyobjloader).

## Building

```bash
cmake -S . -B build
cmake --build build
```

`render3d` is a static library exposing the `render3d::render3d` CMake target.

Options:

| Option | Default | Effect |
|---|---|---|
| `RENDER3D_BUILD_TESTS` | `OFF` | Build GoogleTest unit tests (fetched automatically) |
| `RENDER3D_BUILD_DOCS`  | `OFF` | Add a `docs` target that runs Doxygen (requires Doxygen) |

```bash
# tests
cmake -S . -B build -DRENDER3D_BUILD_TESTS=ON && cmake --build build
cd build && ctest --output-on-failure

# API docs (HTML in build/docs/html)
cmake -S . -B build -DRENDER3D_BUILD_DOCS=ON && cmake --build build --target docs
```

### Consuming from another project

```cmake
include(FetchContent)
FetchContent_Declare(render3d
    GIT_REPOSITORY https://github.com/m-alcu/render3d.git
    GIT_TAG master)
FetchContent_MakeAvailable(render3d)

target_link_libraries(your_app PRIVATE render3d::render3d)
```

Then include headers under the `render3d/` prefix:

```cpp
#include <render3d/scene.hpp>
#include <render3d/renderer.hpp>
```

## Architecture

### Pipeline

1. **Scene** (`scene.hpp`) — container for the ECS registry, camera, backgrounds,
   the pixel buffer and z-buffer, and scene-wide render settings.
2. **Renderer** (`renderer.hpp`) — drives a frame: clears buffers, renders shadow
   maps from each light, draws the background, then rasterizes every renderable.
3. **Rasterizer<Effect>** (`rasterizer/`) — template parameterized by an Effect.
   Transforms vertices, culls back-faces, clips against the frustum, and walks
   scanlines with per-pixel z-test.
4. **Effects** (`effects/`) — define the per-vertex / per-pixel shading.

### ECS

Entities are ids; components are plain data held in `ComponentStore`s inside a
`Registry`. Systems (`*_system.hpp`) are free-function namespaces operating over
stores. Relevant components: `TransformComponent`, `MeshComponent`,
`MaterialComponent`, `LightComponent`, `ShadowComponent`, `RenderComponent`.

### Effects (shading models)

An Effect is a struct bundling three nested types:

- `VertexShader` — object space → world/NDC/screen, computes rotated normals.
- `GeometryShader` — fixes up vertices produced by clipping.
- `PixelShader` — per-pixel color (lighting, shadows, texture sampling).

`Renderer` holds one `Rasterizer<Effect>` per `Shading` mode and dispatches per
entity based on its `RenderComponent::shading`.

**Adding a new Effect:** create `effects/my_effect.hpp` defining a `MyEffect`
struct with the three nested shader types (use an existing one such as
`PhongEffect` as a template), add a `Shading` enum value, and register a
`Rasterizer<MyEffect>` in `Renderer`'s constructor.

## Examples

A ready-to-build version of the snippet below lives in
[`examples/minimal`](examples/minimal). It renders a triangle and writes the
frame to `minimal.ppm`.

```bash
# As part of this tree:
cmake -S . -B build -DRENDER3D_BUILD_EXAMPLES=ON
cmake --build build --target minimal
./build/examples/minimal/minimal      # writes minimal.ppm

# Standalone (the example fetches render3d itself):
cmake -S examples/minimal -B build-example
cmake --build build-example
```

## Minimal embedding example

```cpp
#include <render3d/scene.hpp>
#include <render3d/renderer.hpp>
#include <render3d/ecs/mesh_system.hpp>

using namespace render3d;

int main() {
    Scene scene(Screen{640, 480});

    // Build one triangle by hand (no file I/O).
    Entity e = scene.createEntity();

    MeshComponent mesh;
    mesh.vertexData = {
        VertexData(-50, -50, -200),
        VertexData( 50, -50, -200),
        VertexData(  0,  50, -200),
    };
    FaceData face;
    face.face.vertexIndices = {0, 1, 2};
    face.face.materialKey   = "mat";
    mesh.faceData = { face };

    // Compute normals + bounds (normally done by an asset/mesh builder).
    MeshSystem::updateFaceNormals(mesh);
    MeshSystem::updateVertexNormals(mesh);
    MeshSystem::updateRadius(mesh);

    MaterialComponent material;
    Material m;
    m.Ka = {0.8f, 0.3f, 0.2f};   // ambient — visible without any lights
    m.Kd = {0.8f, 0.3f, 0.2f};   // diffuse — picks up light contributions
    material.materials["mat"] = m;

    RenderComponent render;
    render.shading = Shading::Flat;

    scene.registry.transforms().add(e, TransformComponent{});
    scene.registry.meshes().add(e, std::move(mesh));
    scene.registry.materials().add(e, std::move(material));
    scene.registry.renders().add(e, render);
    scene.entities.push_back(e);

    scene.setup();
    scene.update(0.016f);

    Renderer renderer;
    renderer.drawScene(scene);

    // scene.pixels now holds width*height ARGB8888 pixels — blit it anywhere.
    // (Add a light entity with a LightComponent to illuminate Kd/specular.)
    return 0;
}
```

## License

See `LICENSE`.
