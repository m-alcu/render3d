// Minimal render3d example.
//
// Builds a colored cube entirely in memory (no file I/O), renders it with the
// software rasterizer, and writes the result to a PPM image so you can see the
// output.

#include <render3d/scene.hpp>
#include <render3d/renderer.hpp>
#include <render3d/ecs/mesh_system.hpp>

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace render3d;

int main() {
    Scene scene(Screen{640, 480});

    // Build a cube by hand: 8 corners, 6 quad faces.
    Entity e = scene.createEntity();

    MeshComponent mesh;
    mesh.vertexData = {
        VertexData(-50, -50, -50), // 0
        VertexData( 50, -50, -50), // 1
        VertexData( 50,  50, -50), // 2
        VertexData(-50,  50, -50), // 3
        VertexData(-50, -50,  50), // 4
        VertexData( 50, -50,  50), // 5
        VertexData( 50,  50,  50), // 6
        VertexData(-50,  50,  50), // 7
    };

    // Each face is a quad wound counter-clockwise as seen from outside, so the
    // computed normals point outward and back-face culling keeps the far faces
    // hidden. Each face gets its own material key so the 3D form is obvious.
    auto addFace = [&](std::initializer_list<int> idx, const char* key) {
        FaceData f;
        f.face.vertexIndices = idx;
        f.face.materialKey   = key;
        mesh.faceData.push_back(f);
    };
    addFace({4, 5, 6, 7}, "front");  // +Z
    addFace({1, 0, 3, 2}, "back");   // -Z
    addFace({5, 1, 2, 6}, "right");  // +X
    addFace({0, 4, 7, 3}, "left");   // -X
    addFace({7, 6, 2, 3}, "top");    // +Y
    addFace({0, 1, 5, 4}, "bottom"); // -Y

    // Compute normals + bounds (normally done by an asset/mesh builder).
    MeshSystem::updateFaceNormals(mesh);
    MeshSystem::updateVertexNormals(mesh);
    MeshSystem::updateRadius(mesh);

    // Emissive materials (illum 1) ignore scene lights, so the colors show as-is.
    // render3d stores colors in the [0,255] range (see slib::vec3::toBgra and
    // MaterialSystem::setEmissiveColor), not [0,1].
    MaterialComponent material;
    auto addMaterial = [&](const char* key, slib::vec3 color) {
        Material m;
        m.illum = 1;
        m.Ke = color;
        m.Ka = color;
        m.Kd = color;
        material.materials[key] = m;
    };
    addMaterial("front",  {229.0f,  89.0f,  51.0f}); // orange
    addMaterial("back",   { 60.0f, 160.0f, 220.0f}); // blue
    addMaterial("right",  { 90.0f, 200.0f, 110.0f}); // green
    addMaterial("left",   {220.0f, 200.0f,  70.0f}); // yellow
    addMaterial("top",    {235.0f, 235.0f, 235.0f}); // white
    addMaterial("bottom", {170.0f,  80.0f, 200.0f}); // purple

    RenderComponent render;
    render.shading = Shading::Flat;

    TransformComponent transform;
    transform.position.z = -250.0f;
    transform.position.xAngle = -25.0f; // tilt so three faces are visible at once
    transform.position.yAngle =  35.0f;
    scene.registry.transforms().add(e, transform);
    scene.registry.meshes().add(e, std::move(mesh));
    scene.registry.materials().add(e, std::move(material));
    scene.registry.renders().add(e, render);
    scene.entities.push_back(e);

    scene.setup();
    scene.orbiting = true; // use lookAt camera path for deterministic framing
    scene.update(0.016f);

    Renderer renderer;
    renderer.drawScene(scene);

    const int w = scene.screen.width;
    const int h = scene.screen.height;

    // Ensure alpha is fully opaque for SDL texture upload/display.
    for (uint32_t& p : scene.pixels) {
        p |= 0xFF000000u;
    }

    bool hasVisiblePixels = false;
    for (uint32_t p : scene.pixels) {
        if ((p & 0x00FFFFFFu) != 0u) {
            hasVisiblePixels = true;
            break;
        }
    }

    if (!hasVisiblePixels) {
        // Fallback debug image to validate SDL window presentation path.
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const uint8_t r = static_cast<uint8_t>((255 * x) / (w - 1));
                const uint8_t g = static_cast<uint8_t>((255 * y) / (h - 1));
                const uint8_t b = static_cast<uint8_t>(255 - r);
                scene.pixels[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] =
                    0xFF000000u | (static_cast<uint32_t>(r) << 16) |
                    (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
            }
        }
        std::printf("Rendered frame was black; showing debug gradient instead\n");
    }

    // scene.pixels now holds width*height ARGB8888 pixels. Write a PPM (P6).
    std::FILE* f = std::fopen("minimal.ppm", "wb");
    if (!f) {
        std::fprintf(stderr, "could not open minimal.ppm for writing\n");
        return 1;
    }
    std::fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (uint32_t p : scene.pixels) {
        unsigned char rgb[3] = {
            static_cast<unsigned char>((p >> 16) & 0xFF),
            static_cast<unsigned char>((p >> 8) & 0xFF),
            static_cast<unsigned char>(p & 0xFF),
        };
        std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);

    std::printf("Rendered %dx%d frame to minimal.ppm\n", w, h);

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("render3d minimal", w, h, SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Surface* surface = SDL_GetWindowSurface(window);
    if (!surface) {
        std::fprintf(stderr, "SDL_GetWindowSurface failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    auto blitSceneToWindow = [&]() {
        SDL_Surface* dst = SDL_GetWindowSurface(window);
        if (!dst) {
            return;
        }

        SDL_LockSurface(dst);
        const int copyW = (w < dst->w) ? w : dst->w;
        const int copyH = (h < dst->h) ? h : dst->h;
        for (int y = 0; y < copyH; ++y) {
            uint8_t* row = static_cast<uint8_t*>(dst->pixels) + static_cast<size_t>(y) * static_cast<size_t>(dst->pitch);
            std::memcpy(row, scene.pixels.data() + static_cast<size_t>(y) * static_cast<size_t>(w),
                        static_cast<size_t>(copyW) * sizeof(uint32_t));
        }
        SDL_UnlockSurface(dst);
        SDL_UpdateWindowSurface(window);
    };

    blitSceneToWindow();

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        blitSceneToWindow();
        SDL_Delay(16);
    }

    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
