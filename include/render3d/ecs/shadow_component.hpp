#pragma once
#include <cstdint>
#include <memory>
#include "../shadow_map.hpp"


namespace render3d {
struct ShadowComponent {
    std::shared_ptr<ShadowMap> shadowMap;
};

}  // namespace render3d
