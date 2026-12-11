#pragma once
#include <vector>
#include "../ecs/mesh_component.hpp"


namespace render3d {
template<class V>
inline std::vector<V> collectPolyVerts(const std::vector<V>& projectedPoints,
                                       const FaceData& faceDataEntry) {
    std::vector<V> polyVerts;
    polyVerts.reserve(faceDataEntry.face.vertexIndices.size());
    for (int j : faceDataEntry.face.vertexIndices) {
        polyVerts.push_back(projectedPoints[j]);
    }
    return polyVerts;
}

// Same as above, but fills a reusable buffer (no allocation once it has grown).
template<class V>
inline void collectPolyVerts(const std::vector<V>& projectedPoints,
                             const FaceData& faceDataEntry,
                             std::vector<V>& out) {
    out.clear();
    for (int j : faceDataEntry.face.vertexIndices) {
        out.push_back(projectedPoints[j]);
    }
}

}  // namespace render3d
