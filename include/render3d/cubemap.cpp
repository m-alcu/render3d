#include "cubemap.hpp"


namespace render3d {
void CubeMap::sample(float dx, float dy, float dz,
                     float& r, float& g, float& b) const {
    if (!loaded) {
        r = 255.0f; g = 0.0f; b = 255.0f; // Magenta fallback
        return;
    }

    float absDx = std::abs(dx);
    float absDy = std::abs(dy);
    float absDz = std::abs(dz);

    int faceIndex;
    float u, v;

    if (absDx >= absDy && absDx >= absDz) {
        // X dominant
        float invAbs = 1.0f / absDx;
        if (dx > 0.0f) {
            faceIndex = static_cast<int>(CubeMapFace::POSITIVE_X);
            u = -dz * invAbs;
            v = -dy * invAbs;
        } else {
            faceIndex = static_cast<int>(CubeMapFace::NEGATIVE_X);
            u =  dz * invAbs;
            v = -dy * invAbs;
        }
    } else if (absDy >= absDx && absDy >= absDz) {
        // Y dominant
        float invAbs = 1.0f / absDy;
        if (dy > 0.0f) {
            faceIndex = static_cast<int>(CubeMapFace::POSITIVE_Y);
            u =  dx * invAbs;
            v =  dz * invAbs;
        } else {
            faceIndex = static_cast<int>(CubeMapFace::NEGATIVE_Y);
            u =  dx * invAbs;
            v = -dz * invAbs;
        }
    } else {
        // Z dominant
        float invAbs = 1.0f / absDz;
        if (dz > 0.0f) {
            faceIndex = static_cast<int>(CubeMapFace::POSITIVE_Z);
            u =  dx * invAbs;
            v = -dy * invAbs;
        } else {
            faceIndex = static_cast<int>(CubeMapFace::NEGATIVE_Z);
            u = -dx * invAbs;
            v = -dy * invAbs;
        }
    }

    // Map from [-1, 1] to [0, 1]
    u = 0.5f * u + 0.5f;
    v = 0.5f * v + 0.5f;

    faces[faceIndex].sample(u, v, r, g, b);
}

}  // namespace render3d
