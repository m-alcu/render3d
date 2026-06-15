#pragma once

#include <cstdint>
#include <cmath>
#include <utility>
#include "background.hpp"
#include "../cubemap.hpp"


namespace render3d {
class Camera; // Forward declaration

// Cubemap skybox background. The 6 cubemap faces are injected (the application
// loads the face images); this class performs no file IO.
class Skybox : public Background {
public:
    Skybox() = default;

    // Construct from an already-populated cubemap.
    explicit Skybox(CubeMap cubemap) : cubemap(std::move(cubemap)) {}

    void draw(uint32_t* pixels, uint16_t height, uint16_t width) override;

    void draw(uint32_t* pixels, uint16_t height, uint16_t width,
              const Camera& camera, float aspectRatio) override;

    CubeMap* getCubeMap() override { return &cubemap; }

private:
    CubeMap cubemap;

    // Cached camera orientation for change detection
    float lastPitch = -999.0f;
    float lastYaw   = -999.0f;
    float lastRoll  = -999.0f;

    bool orientationChanged(const Camera& camera) const;
};

}  // namespace render3d
