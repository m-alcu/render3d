#include "image_png.hpp"


namespace render3d {
void Imagepng::draw(uint32_t *pixels, uint16_t high_in, uint16_t width_in) {

    if (!getNeedsUpdate()) {
        return; // No need to update if not required
    }

    if (!image.isValid()) {
        return;
    }

    const int img_width = image.w;
    const int img_height = image.h;
    const RGBA8* src = image.pixels();

    for (uint16_t y = 0; y < high_in; ++y) {
        for (uint16_t x = 0; x < width_in; ++x) {

            // Repeat or clip the image as required
            unsigned src_x = (x < static_cast<unsigned>(img_width)) ? x : (x % img_width);
            unsigned src_y = (y < static_cast<unsigned>(img_height)) ? y : (y % img_height);

            const RGBA8& px = src[src_y * img_width + src_x];

            // ARGB output
            pixels[y * width_in + x] = (static_cast<uint32_t>(px.a) << 24)
                                     | (static_cast<uint32_t>(px.r) << 16)
                                     | (static_cast<uint32_t>(px.g) << 8)
                                     |  static_cast<uint32_t>(px.b);
        }
    }

    setNeedsUpdate(false);
}

}  // namespace render3d
