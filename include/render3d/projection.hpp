#pragma once

#include <cstdint>
#include "slib.hpp"


namespace render3d {
// Converts a 16.16 fixed-point screen coordinate held in a float to int32_t.
// Vertices far outside the frustum can produce values beyond int32 range
// (undefined behaviour on conversion); clamping keeps them representable
// and leaves room for the additions done while clipping/rasterizing.
inline int32_t toFixed16(float v) {
    constexpr float kLimit = 268435456.0f; // 2^28 (4096 px in 16.16)
    return static_cast<int32_t>(v < -kLimit ? -kLimit : (v > kLimit ? kLimit : v));
}

template<typename vertex>
class Projection
{
public:
   Projection() {}

   // Project vertex to screen coordinates in 16.16 fixed-point format
   // Returns false if point is behind camera (w <= 0)
   static bool view(const int32_t width, const int32_t height, vertex& p) {
       if (p.clip.w <= 0.0001f) {
           return false;
       }

       if (p.dirty) {
           constexpr float FP = 65536.0f;
           float oneOverW = 1.0f / p.clip.w;
           float halfW_FP = width  * (0.5f * FP);
           float halfH_FP = height * (0.5f * FP);
           float cxFP = (width  * 0.5f + 0.5f) * FP;
           float cyFP = (height * 0.5f + 0.5f) * FP;

           p.p_x = toFixed16(p.clip.x * oneOverW * halfW_FP + cxFP);
           p.p_y = toFixed16(-p.clip.y * oneOverW * halfH_FP + cyFP);
           p.p_z = p.clip.z * oneOverW;
           p.worldOverW = p.world * oneOverW;
           p.oneOverW = oneOverW;
           p.dirty = false;
       }
       return true;
   }

    static bool texturedView(const int32_t width, const int32_t height, vertex& p) {
       if (p.clip.w <= 0.0001f) {
           return false;
       }

       if (p.dirty) {
            constexpr float FP = 65536.0f;
            float oneOverW = 1.0f / p.clip.w;
            float halfW_FP = width  * (0.5f * FP);
            float halfH_FP = height * (0.5f * FP);
            float cxFP = (width  * 0.5f + 0.5f) * FP;
            float cyFP = (height * 0.5f + 0.5f) * FP;

            p.p_x = toFixed16(p.clip.x * oneOverW * halfW_FP + cxFP);
            p.p_y = toFixed16(-p.clip.y * oneOverW * halfH_FP + cyFP);

            p.p_z = p.clip.z * oneOverW;
            p.worldOverW = p.world * oneOverW;
            p.texOverW = p.tex * oneOverW;
            p.dirty = false;
       }
       return true;
   }
};

}  // namespace render3d
