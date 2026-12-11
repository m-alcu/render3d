#pragma once
#include <cstdint>
#include "slib.hpp"
#include "material.hpp"
#include "z_buffer.hpp"
#include "bresenham.hpp"


namespace render3d {
template<class V>
class Polygon
{
public:
    std::vector<V> points;
    slib::vec3 rotatedFaceNormal;
    Material* material = nullptr; // nullptr for depth-only (shadow) polygons

    Polygon() = default;
    Polygon(std::vector<V> _points, slib::vec3 _fn, Material* _material = nullptr)
        : points(std::move(_points)), rotatedFaceNormal(_fn), material(_material) {}
    Polygon(std::vector<V> _points, slib::vec3 _fn, Material& _material)
        : Polygon(std::move(_points), _fn, &_material) {}

    void drawWireframe(uint32_t color, uint32_t* pixels, int screenWidth, int screenHeight, ZBuffer* zBuffer) {
        const size_t n = points.size();
        for (size_t i = 0, j = n - 1; i < n; j = i++) {
            auto& v0 = points[j];
            auto& v1 = points[i];
            drawBresenhamLine(v0.p_x >> 16, v0.p_y >> 16, v0.p_z,
                              v1.p_x >> 16, v1.p_y >> 16, v1.p_z,
                              pixels, color, screenWidth, screenHeight, zBuffer);
        }
    }
};

}  // namespace render3d
