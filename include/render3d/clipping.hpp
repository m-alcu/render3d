#pragma once
#include <vector>
#include "polygon.hpp"
#include "scene.hpp" // If needed for material, etc.


namespace render3d {
enum class ClipPlane {
    Left, Right, Bottom, Top, Near, Far
};

/*
Clipping is done using the Sutherland-Hodgman algorithm (1974) in clip space.
The Sutherland-Hodgman algorithm is a polygon clipping algorithm that clips a polygon against a convex clipping region.
The algorithm works by iterating through each edge of the polygon and checking if the vertices are inside or outside the clipping plane.
If a vertex is inside, it is added to the output polygon. If a vertex is outside, the algorithm checks if the previous vertex was inside. If it was, the edge between the two vertices is clipped and the intersection point is added to the output polygon.
The algorithm continues until all edges have been processed.
https://en.wikipedia.org/wiki/Sutherland%E2%80%93Hodgman_algorithm
*/


template<typename Vertex> bool IsInside(const Vertex& v, ClipPlane plane);
template<typename Vertex> void ClipAgainstPlane(const std::vector<Vertex>& poly, std::vector<Vertex>& output, ClipPlane plane);

// Clips `points` in place against the view frustum. `scratch` is a reusable
// work buffer (its contents are clobbered). Planes every vertex is inside of
// are skipped. On return `points` is empty if the polygon is fully outside.
template<typename Vertex>
void ClipPolygonInPlace(std::vector<Vertex>& points, std::vector<Vertex>& scratch) {
    for (ClipPlane plane : {ClipPlane::Left, ClipPlane::Right, ClipPlane::Bottom,
        ClipPlane::Top, ClipPlane::Near, ClipPlane::Far}) {

        bool allInside = true;
        for (const auto& v : points) {
            if (!IsInside(v, plane)) {
                allInside = false;
                break;
            }
        }
        if (allInside) continue;

        ClipAgainstPlane(points, scratch, plane);
        std::swap(points, scratch);
        if (points.empty()) return;
    }
}

// Convenience wrapper returning a clipped copy of the polygon.
template<typename Vertex>
Polygon<Vertex> ClipCullPolygon(const Polygon<Vertex>& t) {
    Polygon<Vertex> result = t;
    std::vector<Vertex> scratch;
    ClipPolygonInPlace(result.points, scratch);
    return result;
}

template<typename Vertex>
void ClipAgainstPlane(const std::vector<Vertex>& poly, std::vector<Vertex>& output, ClipPlane plane) {
    output.clear();
    const size_t n = poly.size();
    if (n == 0) return;

    size_t prevIdx = n - 1;
    bool prevInside = IsInside(poly[prevIdx], plane);

    for (size_t i = 0; i < n; ++i) {
        bool currInside = IsInside(poly[i], plane);

        if (currInside != prevInside) {
            if (prevInside) {
                float alpha = ComputeAlpha(poly[prevIdx], poly[i], plane);
                output.push_back(poly[prevIdx] + (poly[i] - poly[prevIdx]) * alpha);
            }
            else {
                float alpha = ComputeAlpha(poly[i], poly[prevIdx], plane);
                output.push_back(poly[i] + (poly[prevIdx] - poly[i]) * alpha);
            }
        }
        if (currInside)
            output.push_back(poly[i]);
        prevIdx = i;
        prevInside = currInside;
    }
}

template<typename Vertex>
bool clipLine(Vertex &a, Vertex &b) {
    for (ClipPlane plane : {ClipPlane::Left, ClipPlane::Right,
                            ClipPlane::Bottom, ClipPlane::Top,
                            ClipPlane::Near, ClipPlane::Far}) {
        bool aInside = IsInside(a, plane);
        bool bInside = IsInside(b, plane);

        if (aInside && bInside) {
        continue;
        }

        if (!aInside && !bInside) {
        return false;
        }

        if (aInside) {
        float alpha = ComputeAlpha(a, b, plane);
        b.clip = a.clip + (b.clip - a.clip) * alpha;
        } else {
        float alpha = ComputeAlpha(b, a, plane);
        a.clip = b.clip + (a.clip - b.clip) * alpha;
        }
    }
    return true;
}

template<typename Vertex>
bool IsInside(const Vertex& v, ClipPlane plane) {
    const auto& p = v.clip;
    switch (plane) {
    case ClipPlane::Left:   return p.x >= -p.w;
    case ClipPlane::Right:  return p.x <= p.w;
    case ClipPlane::Bottom: return p.y >= -p.w;
    case ClipPlane::Top:    return p.y <= p.w;
    case ClipPlane::Near:   return p.z >= -p.w;
    case ClipPlane::Far:    return p.z <= p.w;
    }
    return false;
}

template<typename Vertex>
float ComputeAlpha(const Vertex& a, const Vertex& b, ClipPlane plane) {
    const auto& pa = a.clip;
    const auto& pb = b.clip;
    float num = 0.0f, denom = 0.0f;

    switch (plane) {
    case ClipPlane::Left:
        num = pa.x + pa.w; denom = (pa.x + pa.w) - (pb.x + pb.w); break;
    case ClipPlane::Right:
        num = pa.x - pa.w; denom = (pa.x - pa.w) - (pb.x - pb.w); break;
    case ClipPlane::Bottom:
        num = pa.y + pa.w; denom = (pa.y + pa.w) - (pb.y + pb.w); break;
    case ClipPlane::Top:
        num = pa.y - pa.w; denom = (pa.y - pa.w) - (pb.y - pb.w); break;
    case ClipPlane::Near:
        num = pa.z + pa.w; denom = (pa.z + pa.w) - (pb.z + pb.w); break;
    case ClipPlane::Far:
        num = pa.z - pa.w; denom = (pa.z - pa.w) - (pb.z - pb.w); break;
    }

    return denom != 0.0f ? num / denom : 0.0f;
}

}  // namespace render3d
