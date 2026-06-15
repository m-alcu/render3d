#pragma once

#include <cstdint>
#include "background.hpp"
#include "../texture.hpp"

// Blits a (tiled) RGBA image across the framebuffer. The image is injected as an
// already-loaded Texture; this class performs no file IO.

namespace render3d {
class Imagepng : public Background {

    public:
        Imagepng() = default;
        explicit Imagepng(Texture image) : image(std::move(image)) {}

        void draw(uint32_t *pixels, uint16_t height, uint16_t width) override;

    private:
        Texture image;
};

}  // namespace render3d
