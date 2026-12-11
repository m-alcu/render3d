#pragma once
#include <iostream>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "../scene.hpp"
#include "../ecs/light_component.hpp"
#include "../ecs/mesh_component.hpp"
#include "../ecs/material_component.hpp"
#include "../ecs/render_component.hpp"
#include "../ecs/transform_component.hpp"
#include "../ecs/transform_system.hpp"
#include "../slib.hpp"
#include "../smath.hpp"
#include "../polygon.hpp"
#include "../clipping.hpp"
#include "rasterizer_slope.hpp"
#include "rasterizer_walker.hpp"
#include "../projection.hpp"
#include "rasterizer_utils.hpp"
#include "../effects/geometry_shaders.hpp"



namespace render3d {
/// @brief Type-erased rasterizer interface so Renderer can hold a table of
///        Rasterizer<Effect> instances keyed by Shading mode.
struct IRasterizer {
    virtual ~IRasterizer() = default;
    virtual void drawRenderable(TransformComponent& transform,
                                MeshComponent& mesh,
                                MaterialComponent& material,
                                Shading shadingMode,
                                Scene* scn) = 0;
};

/**
 * @brief Scanline rasterizer parameterized by an @c Effect.
 *
 * An Effect bundles three nested types — VertexShader, GeometryShader and
 * PixelShader — that define a shading model. The rasterizer transforms
 * vertices, performs back-face culling, clips against the view frustum
 * (Sutherland–Hodgman), and walks scanlines with a per-pixel z-test, calling
 * the Effect's PixelShader for each covered pixel.
 *
 * @tparam Effect Shading model providing Vertex/VertexShader/GeometryShader/PixelShader.
 */
template<class Effect>
class Rasterizer : public IRasterizer {
    public:
        using vertex = typename Effect::Vertex;

        void drawRenderable(TransformComponent& transform,
                            MeshComponent& mesh,
                            MaterialComponent& material,
                            Shading shadingMode,
                            Scene* scn) override {
            transformComponent = &transform;
            meshComponent = &mesh;
            materialComponent = &material;
            shading = shadingMode;
            scene = scn;
            screenWidth = scene->screen.width;
            screenHeight = scene->screen.height;

            processVertices();
            drawFaces();
        }

    private:
        std::vector<vertex> projectedPoints;
        TransformComponent* transformComponent = nullptr;
        MeshComponent* meshComponent = nullptr;
        MaterialComponent* materialComponent = nullptr;
        Scene* scene = nullptr;
        Shading shading = Shading::Flat;
        int32_t screenWidth = 0;
        int32_t screenHeight = 0;
        Effect effect;
        Polygon<vertex> scratchPoly;
        std::vector<vertex> clipScratch;

        void processVertices() {
            projectedPoints.resize(meshComponent->vertexData.size());
            const int n = static_cast<int>(meshComponent->vertexData.size());

#ifdef _OPENMP
            #pragma omp parallel for if(n > 1000)
#endif
            for (int i = 0; i < n; ++i) {
                projectedPoints[i] = effect.vs(meshComponent->vertexData[i], *transformComponent, *scene);
            }
            // Counted outside the (possibly parallel) loop to avoid a data race.
            scene->stats.verticesProcessed += static_cast<uint32_t>(n);
        }

        // Material used for faces whose materialKey is missing from the
        // MaterialComponent (magenta, so the problem is visible).
        static Material& fallbackMaterial() {
            static Material m = [] {
                Material mat{};
                mat.Ka = {255.0f, 0.0f, 255.0f};
                mat.Kd = {255.0f, 0.0f, 255.0f};
                return mat;
            }();
            return m;
        }

        Material& materialFor(const FaceData& face) {
            auto& materials = materialComponent->materials;
            auto it = materials.find(face.face.materialKey);
            return it != materials.end() ? it->second : fallbackMaterial();
        }

        void drawFaces() {
            struct FaceDepth {
                int faceIndex;
                float depth;
            };
            std::vector<FaceDepth> visibleFaces;
            visibleFaces.reserve(meshComponent->faceData.size());

            for (int i = 0; i < static_cast<int>(meshComponent->faceData.size()); ++i) {
                const auto& faceDataEntry = meshComponent->faceData[i];
                slib::vec3 normal = TransformSystem::rotateNormal(*transformComponent, faceDataEntry.faceNormal);
                vertex p1 = projectedPoints[faceDataEntry.face.vertexIndices[0]];

                if (shading == Shading::Wireframe || scene->camera.isVisibleFromCamera(p1.world, normal))
                    visibleFaces.push_back({i, p1.p_z});
            }

            if (scene->depthSortEnabled) {
                std::sort(visibleFaces.begin(), visibleFaces.end(),
                    [](const FaceDepth& a, const FaceDepth& b) { return a.depth < b.depth; });
            }

            // Single-threaded until there is a tile-based rasterizer.
            // scratchPoly / clipScratch are reused so faces do not allocate.
            for (const auto& fd : visibleFaces) {
                const auto& faceDataEntry = meshComponent->faceData[fd.faceIndex];
                scratchPoly.rotatedFaceNormal = TransformSystem::rotateNormal(*transformComponent, faceDataEntry.faceNormal);
                scratchPoly.material = &materialFor(faceDataEntry);
                collectPolyVerts(projectedPoints, faceDataEntry, scratchPoly.points);
                clipAndDraw(scratchPoly);
            }
        }

        inline void clipAndDraw(Polygon<vertex>& poly) {
            ClipPolygonInPlace(poly.points, clipScratch);
            if (!poly.points.empty()) {
                drawPolygon(poly);
                scene->stats.addDrawCall();
            }
        }

        void drawPolygon(Polygon<vertex>& polygon) {
            effect.gs(polygon, screenWidth, screenHeight);
            scene->stats.addPoly();
            uint32_t* pixels = scene->pixels.data();
            if (shading == Shading::Wireframe) {
                polygon.drawWireframe(WHITE_COLOR, pixels, screenWidth, screenHeight, scene->zBuffer.get());
            } else {
                rasterizeFilledPolygon(polygon, pixels);
            }
        }

        void rasterizeFilledPolygon(Polygon<vertex>& polygon, uint32_t* pixels) {
            EdgeWalker<vertex> walker(polygon.points, screenWidth);
            walker.walk([&](int xStart, int xEnd, int dx, Slope<vertex>& left, Slope<vertex>& right) {
                float invDx = 1.0f / dx;
                vertex vStart = left.get();
                vertex vStep = (right.get() - vStart) * invDx;

                for (int x = xStart; x < xEnd; ++x) {
                    if (scene->zBuffer->TestAndSet(x, vStart.p_z)) {
                        pixels[x] = effect.ps(vStart, *scene, polygon);
                        scene->stats.addPixel();
                    }
                    vStart.hraster(vStep);
                }
            });
        }
};

}  // namespace render3d
