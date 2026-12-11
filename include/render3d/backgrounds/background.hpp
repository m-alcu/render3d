#pragma once

#include <cstdint>
#include <memory>


namespace render3d {
class Camera; // Forward declaration
class CubeMap; // Forward declaration

// Identifies a concrete background implementation. The mapping from this enum to
// a constructed Background (which may load files) lives in the application's
// background factory; the enum stays here so the renderer/Scene can carry it.
enum class BackgroundType {
    DESERT,
    IMAGE_PNG,
    TWISTER,
    SKYBOX,
    HDR_PANORAMA
};

inline const char* backgroundNames[] = {
    "Desert",
    "Image PNG",
    "Twister",
    "Skybox",
    "HDR Panorama"
};

/**
 * @brief Abstract full-screen background filled before geometry is drawn.
 *
 * Implementations (procedural Desert, cubemap Skybox, equirectangular
 * HdrPanorama, image blit) render into the frame's pixel buffer. Any image data
 * a background needs is injected by the application via its constructor — the
 * library performs no file I/O.
 */
class Background {

    public:
        virtual void draw(uint32_t *pixels, uint16_t height, uint16_t width) = 0;

        // Extended draw with camera data (for camera-aware backgrounds like Skybox).
        // Default delegates to the basic draw().
        virtual void draw(uint32_t *pixels, uint16_t height, uint16_t width,
                          const Camera& /*camera*/, float /*aspectRatio*/) {
            draw(pixels, height, width);
        }

        bool getNeedsUpdate() {
            return needsUpdate;
        }

        void setNeedsUpdate(bool update) {
            needsUpdate = update;
        }

        virtual CubeMap* getCubeMap() { return nullptr; }

        virtual ~Background() {}

    private:
        bool needsUpdate = true;
};

}  // namespace render3d
