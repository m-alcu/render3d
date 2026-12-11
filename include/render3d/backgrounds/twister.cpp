#include <algorithm>
#include <chrono>
#include "twister.hpp"



namespace render3d {
void Twister::texLine(uint32_t* pixels, int /*pitch*/, int x1, int x2, int v, int l, const Texture& tex, int width) {
    int dx = std::abs(x2 - x1);
    if (dx == 0) return;

    const int repeats = 1; // Change to make the bands narrower or wider

    for (int x = x1; x < x2 && x < width; ++x) {
        float tx = float(x - x1) / dx;
        int cx = int(tx * tex.w * repeats) % tex.w;
        int cy = v % tex.h;
        const RGBA8& px = tex.pixels()[cy * tex.w + cx];

        float scale = (255.0f - l) / 255.0f;
        float r = px.r * scale;
        float g = px.g * scale;
        float b = px.b * scale;

        pixels[x + width * v] = slib::vec3(r, g, b).toBgra();
    }
}

void Twister::rasterScan(uint32_t* pixels, int pitch, int v, float* x, const Texture& tex, int width) {
    float lum[4];
    for (int i = 0; i < 4; ++i) {
        float len = 0.25f + std::abs(x[i] - x[(i + 1) % 4]);
        lum[i] = 255.0f - len * 255.0f;
    }

    for (int i = 0; i < 4; ++i) {
        x[i] = x[i] / 8.0f + 0.75f;
        x[i] *= width;
    }

    for (int i = 0; i < 4; ++i) {
        int xi = int(x[i]);
        int xi1 = int(x[(i + 1) % 4]);
        if (xi < xi1)
            texLine(pixels, pitch, xi, xi1, v, int(lum[i]), tex, width);
    }
}

void Twister::draw(uint32_t *pixels, uint16_t height, uint16_t width) {

    if (!tex.isValid() || !tex2.isValid()) {
        return; // Textures not injected
    }

    // Now we have image (RGBA 8bit data), img_width, img_height
    // Fill the destination buffer
    for (uint16_t y = 0; y < height; ++y) {
        for (uint16_t x = 0; x < width; ++x) {

            // Repeat or clip the image as required
            unsigned src_x = (x < tex2.w) ? x : (x % tex2.w);
            unsigned src_y = (y < tex2.h) ? y : (y % tex2.h);

            const RGBA8& px = tex2.pixels()[src_y * tex2.w + src_x];

            uint8_t r = px.r >> 2;
            uint8_t g = px.g >> 2;
            uint8_t b = px.b >> 2;
            uint8_t a = px.a;

            // You can choose any pixel format. Let's use ARGB here.
            pixels[y * width + x] = (a << 24) | (r << 16) | (g << 8) | b;
        }
    }
    
    float vamp = 0.0f;
    float roto = 0.0f;

    for (int v = 0; v < height; ++v) {
        float fv = float(v) / height;

        // Periodic variation over height (v), like a sine wave from top to bottom
        float phaseOffset = std::sin(fv * 10.0f + theta) * 0.5f;   // 10.0 = freq, 1.0 = phase depth
        float amplitude    = 0.90f + 0.10f * std::sin(fv * 6.0f + theta * 1.5f); // 6.0 = vertical cycles, 0.10 = how much amplitude changes

        float x[4];
        for (int i = 0; i < 4; ++i) {
            float localTheta = theta + float(i) * (PI / 2) + phaseOffset;
            x[i] = amplitude * std::sin(vamp * fv + roto + localTheta);
        }

        rasterScan(pixels, 0, v, x, tex, width);
        
    }

    // Advance with wall-clock time (0.035 rad per 60 Hz frame) so the animation
    // speed does not depend on the frame rate.
    const auto now = std::chrono::steady_clock::now();
    if (hasLastDraw) {
        const float dt = std::min(std::chrono::duration<float>(now - lastDraw).count(), 0.1f);
        theta += 0.035f * 60.0f * dt;
    }
    lastDraw = now;
    hasLastDraw = true;

    setNeedsUpdate(true);

}

}  // namespace render3d
