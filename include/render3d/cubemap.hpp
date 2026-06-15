#pragma once

#include "texture.hpp"
#include <array>
#include <cmath>
#include <string>


namespace render3d {
enum class CubeMapFace : int {
    POSITIVE_X = 0, // Right
    NEGATIVE_X = 1, // Left
    POSITIVE_Y = 2, // Top
    NEGATIVE_Y = 3, // Bottom
    POSITIVE_Z = 4, // Front
    NEGATIVE_Z = 5  // Back
};

/**
 * @brief Six-face cubemap sampled by a 3D direction. Faces are injected as
 *        Textures (the application loads the images); no file I/O here.
 */
class CubeMap {
public:
    // Inject all 6 face textures at once, ordered by CubeMapFace
    // (px=+X, nx=-X, py=+Y, ny=-Y, pz=+Z, nz=-Z). The cubemap becomes valid
    // only if every supplied face is itself valid.
    void setFaces(std::array<Texture, 6> newFaces) {
        faces = std::move(newFaces);
        loaded = true;
        for (const auto& face : faces) {
            if (!face.isValid()) {
                loaded = false;
                break;
            }
        }
    }

    // Inject a single face texture.
    void setFace(CubeMapFace face, Texture texture) {
        faces[static_cast<int>(face)] = std::move(texture);
        loaded = true;
        for (const auto& f : faces) {
            if (!f.isValid()) {
                loaded = false;
                break;
            }
        }
    }

    // Sample cubemap given a 3D direction vector (need not be normalized).
    // Returns color as (r, g, b) in [0, 255] range.
    void sample(float dx, float dy, float dz,
                float& r, float& g, float& b) const;

    bool isValid() const { return loaded; }

private:
    std::array<Texture, 6> faces;
    bool loaded = false;
};

}  // namespace render3d
