#pragma once
#include <chrono>

#include <cstdint>
#include <cmath>
#include <utility>
#include "background.hpp"
#include "../slib.hpp"
#include "../constants.hpp"
#include "../texture.hpp"

// Animated "twister" effect driven by two injected band textures. No file IO.

namespace render3d {
class Twister : public Background {

    public:
        Twister() = default;
        Twister(Texture light, Texture dark)
            : tex(std::move(light)), tex2(std::move(dark)) {}

        void draw(uint32_t *pixels, uint16_t height, uint16_t width) override;

    private:

        Texture tex;
        Texture tex2;
        float theta = 0.0f; // Angle for the twister effect
        std::chrono::steady_clock::time_point lastDraw{};
        bool hasLastDraw = false;

        void texLine(uint32_t* pixels, int pitch, int x1, int x2, int v, int l, const Texture& tex, int width);
        void rasterScan(uint32_t* pixels, int pitch, int v, float* x, const Texture& tex, int width);

};

}  // namespace render3d
