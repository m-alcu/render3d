#pragma once
#include <cmath>
#include "../scene.hpp"
#include "../slib.hpp"
#include "../smath.hpp"


namespace render3d {
namespace lighting {

inline float sampleShadow(const Scene& scene, const FrameLight& fl,
                           const slib::vec3& worldPos, float diff) {
    if (!scene.shadowsEnabled || !fl.shadowMap) return 1.0f;
    return fl.shadowMap->sampleShadow(worldPos, diff, fl.light->position);
}

// Unit vector from the surface point towards the camera.
inline slib::vec3 viewDirection(const Scene& scene, const slib::vec3& worldPos) {
    return smath::normalize(scene.camera.pos - worldPos);
}

// Phong: R = 2(N·L)N - L, dot(R, V)
// Blinn-Phong: H = normalize(L + V), dot(N, H)
// N, L and V are unit vectors; V points from the surface to the viewer.
inline float specular(const slib::vec3& N, const slib::vec3& L,
                      const slib::vec3& V, float Ns, bool blinn) {
    if (blinn) {
        slib::vec3 H = smath::normalize(L + V);
        return std::pow(std::max(0.0f, smath::dot(N, H)), Ns);
    } else {
        slib::vec3 R = N * 2.0f * smath::dot(N, L) - L;
        return std::pow(std::max(0.0f, smath::dot(R, V)), Ns);
    }
}

} // namespace lighting

}  // namespace render3d
