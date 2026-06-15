#pragma once
#include <map>
#include <string>
#include "../material.hpp"


namespace render3d {
struct MaterialComponent {
    std::map<std::string, Material> materials;
};

}  // namespace render3d
