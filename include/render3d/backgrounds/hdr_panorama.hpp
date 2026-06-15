#pragma once

#include <cstdint>
#include <cmath>
#include <vector>
#include "background.hpp"


namespace render3d {
class Camera;

// Equirectangular HDR environment background. The float RGB panorama data is
// injected (the application loads the .hdr file); this class performs no file IO.
class HdrPanorama : public Background {
public:
    HdrPanorama() = default;

    // data must contain imgWidth * imgHeight * 3 floats (linear RGB, row-major).
    HdrPanorama(int imgWidth, int imgHeight, std::vector<float> data)
        : hdrData(std::move(data)), imgWidth(imgWidth), imgHeight(imgHeight) {}

    void draw(uint32_t* pixels, uint16_t height, uint16_t width) override;
    void draw(uint32_t* pixels, uint16_t height, uint16_t width,
              const Camera& camera, float aspectRatio) override;

    bool isValid() const { return !hdrData.empty() && imgWidth > 0 && imgHeight > 0; }

    float exposure = 10.0f;

private:
    std::vector<float> hdrData;
    int imgWidth = 0;
    int imgHeight = 0;

    float lastPitch = -999.0f;
    float lastYaw   = -999.0f;
    float lastRoll  = -999.0f;

    void sampleEquirectangular(float dx, float dy, float dz,
                               float& r, float& g, float& b) const;
    bool orientationChanged(const Camera& camera) const;
};

}  // namespace render3d
