#pragma once
#include "slib.hpp"
#include "smath.hpp"
#include <algorithm>
#include <cmath>


namespace render3d {
enum class LightType { Directional, Point, Spot };

class Light {
public:
  LightType type;   // Light kind
  slib::vec3 color; // RGB intensity
  float intensity;  // Global strength multiplier

  // Directional / Spot: the direction the light travels, i.e. from the light
  // towards the lit surfaces. {0,-1,0} shines straight down.
  slib::vec3 direction;

  // Point / Spot
  slib::vec3 position; // world-space location
  float radius;        // attenuation radius

  // Spot
  float innerCutoff; // cos(angle in radians)
  float outerCutoff; // cos(angle in radians, for smooth edge)

  Light(LightType type = LightType::Directional,
        const slib::vec3 &color = {1.0f, 1.0f, 1.0f}, float intensity = 1.0f)
      : type(type), color(color), intensity(intensity),
        direction({0.0f, -1.0f, 0.0f}), position({0.0f, 0.0f, 0.0f}),
        radius(100.0f), innerCutoff(std::cos(0.5f)), // ~60º cone
        outerCutoff(std::cos(0.7f))                  // ~80º cone
  {}

  // Direction vector from a surface point towards light
  slib::vec3 getDirection(const slib::vec3 &surfacePos) const {
    switch (type) {
    case LightType::Directional:
      return smath::normalize(direction * -1.0f);
    case LightType::Point:
      return smath::normalize(position - surfacePos);
    case LightType::Spot:
      return smath::normalize(position - surfacePos);
    }
    return {0, 0, 0}; // fallback
  }

  // Attenuation factor in [0, 1] (distance falloff + spotlight cone).
  // Does not include `intensity`: shaders multiply by it separately.
  float getAttenuation(const slib::vec3 &surfacePos) const {
    if (type == LightType::Directional) {
      return 1.0f; // no attenuation
    }

    float dist2 = smath::dot(position - surfacePos, position - surfacePos);
    float attenuation = 1.0f / (1.0f + dist2 / (radius * radius));

    if (type == LightType::Spot) {
      slib::vec3 L = smath::normalize(surfacePos - position);
      float theta = smath::dot(L, smath::normalize(direction));

      // smooth falloff between inner/outer cutoff
      float epsilon = innerCutoff - outerCutoff;
      float spotFactor =
          std::clamp((theta - outerCutoff) / epsilon, 0.0f, 1.0f);

      attenuation *= spotFactor;
    }

    return attenuation;
  }

  bool isVisibleFromLight(const slib::vec3 &surfacePos, const slib::vec3 &faceNormal) const {
    slib::vec3 normalizedLightDir = getDirection(surfacePos);
    float dotResult = smath::dot(faceNormal, normalizedLightDir);
    return dotResult > 0.0f;
  }
};

}  // namespace render3d
