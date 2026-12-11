#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "camera.hpp"
#include "cubemap.hpp"
#include "renderer_fonts.hpp"
#include "light.hpp"
#include "shadow_map.hpp"
#include "slib.hpp"
#include "smath.hpp"
#include "stats.hpp"
#include "z_buffer.hpp"
#include "backgrounds/background.hpp"
#include "ecs/light_system.hpp"
#include "ecs/mesh_system.hpp"
#include "ecs/name_component.hpp"
#include "ecs/registry.hpp"
#include "ecs/shadow_system.hpp"
#include "ecs/transform_system.hpp"


namespace render3d {
enum class SceneType {
  YAML,
  BUILTIN_COUNT = YAML
};

typedef struct Screen {
  int32_t width;
  int32_t height;
} Screen;

// A light as seen by the pixel shaders during one frame: resolved once per
// frame so shaders do not look components up per pixel.
struct FrameLight {
  Entity entity;
  const Light* light;
  const ShadowMap* shadowMap; // nullptr when the light casts no shadows
};

/**
 * @brief Holds everything needed to render one view: an ECS registry of
 *        entities, a camera, an optional background, the output pixel buffer
 *        and z-buffer, and scene-wide render settings (shadows, PCF, etc.).
 *
 * The application populates the registry (meshes/materials/lights it loaded)
 * and injects a background via setBackground(); Renderer reads this and writes
 * the frame into @ref pixels as ARGB8888.
 */
class Scene {
public:
  // --- Construction / Destruction ---

  Scene(const Screen &scr)
      : screen(scr), spaceMatrix(smath::identity()),
        zBuffer(std::make_shared<ZBuffer>(scr.width, scr.height)),
        pixels(scr.width * scr.height, 0),
        backg(scr.width * scr.height, 0) {
  }

  // --- Lifecycle ---

  virtual void setup() {
    if (!entities.empty()) {
      Entity entity = entities[0];
      auto* transform = registry.transforms().get(entity);
      auto* mesh = registry.meshes().get(entity);
      if (transform && mesh) {
        TransformSystem::updateTransform(*transform);
        camera.orbitTarget = TransformSystem::getWorldCenter(*transform);
      }
    }
    MeshSystem::updateAllBoundsIfDirty(registry.meshes());
    camera.setOrbitFromCurrent();
  }

  virtual void update(float dt) {
    TransformSystem::updateAllOrbits(registry.transforms(), dt);
    TransformSystem::updateAllRotations(registry.transforms(), dt);
    TransformSystem::updateAllTransforms(registry.transforms());
    LightSystem::syncPositions(registry);
    ShadowSystem::ensureShadowMaps(registry.shadows(), registry.lights(), pcfRadius, useCubemapShadows, cubeShadowMaxSlopeBias);
    MeshSystem::updateAllBoundsIfDirty(registry.meshes());

    updateSceneBounds();
  }

  // Rebuilds frameLights from the registry. Called by Renderer each frame.
  void collectFrameLights() {
    frameLights.clear();
    for (const auto& [entity, lightComp] : registry.lights()) {
      const auto* sc = registry.shadows().get(entity);
      frameLights.push_back({entity, &lightComp.light,
                             sc ? sc->shadowMap.get() : nullptr});
    }
  }

  // --- Entity management ---

  Entity createEntity() {
    Entity entity = registry.createEntity();
    entities.push_back(entity);
    return entity;
  }

  void clearAllEntities() {
    entities.clear();
    registry.clear();
  }

  // --- Queries ---

  slib::vec3 getWorldCenter(Entity entity) const {
    auto* transform = registry.transforms().get(entity);
    if (!transform) return {};
    return TransformSystem::getWorldCenter(*transform);
  }

  auto& lights() { return registry.lights(); }
  const auto& lights() const { return registry.lights(); }
  auto& shadows() { return registry.shadows(); }
  const auto& shadows() const { return registry.shadows(); }
  CubeMap* getCubeMap() const { return background ? background->getCubeMap() : nullptr; }

  // Inject the background implementation. The application constructs concrete
  // backgrounds (loading any files they need) and hands ownership to the scene.
  void setBackground(std::unique_ptr<Background> bg) {
    background = std::move(bg);
  }

  void drawBackground() {
    if (!background) {
      std::fill(pixels.begin(), pixels.end(), 0xFF000000u);
      return;
    }
    float aspectRatio = static_cast<float>(screen.width) / screen.height;
    background->draw(backg.data(), screen.height, screen.width, camera, aspectRatio);
    std::copy(backg.begin(), backg.end(), pixels.begin());
  }

  // --- ECS data ---

  std::vector<Entity> entities;
  Registry registry;

  // --- Rendering state ---

  Screen screen;
  slib::mat4 spaceMatrix;
  std::shared_ptr<ZBuffer> zBuffer;
  std::vector<uint32_t> pixels;
  Stats stats;
  std::vector<FrameLight> frameLights; // valid during Renderer::drawScene

  // --- Camera ---

  Camera camera;
  bool orbiting = false;

  // --- Scene settings ---

  SceneType sceneType = SceneType::YAML;
  std::string name;
  slib::vec3 sceneCenter{};
  float sceneRadius = 0.0f;

  bool shadowsEnabled = true;
  bool showShadowMapOverlay = false;
  bool showAxes = false;
  bool depthSortEnabled = true;
  bool blinnPhong = false;
  int pcfRadius = SHADOW_PCF_RADIUS;
  bool useCubemapShadows = true; // Enable omnidirectional cubemap shadows for point lights
  RendererFonts::FontType font = RendererFonts::FontType::ZXSpectrum;

  // Shadow bias configuration
  float cubeShadowMaxSlopeBias = CUBE_SHADOW_MAX_SLOPE_BIAS;

  // --- Background ---

  BackgroundType backgroundType = BackgroundType::DESERT;
  std::vector<uint32_t> backg;
  std::unique_ptr<Background> background; // injected by the application via setBackground()

  // --- UI state ---

  int selectedEntityIndex = 0;

private:
  void updateSceneBounds() {
    slib::vec3 sum{};
    int count = 0;
    for (auto& [entity, t] : registry.transforms()) {
      if (!registry.lights().has(entity)) {
        sum += slib::vec3{t.position.x, t.position.y, t.position.z};
        count++;
      }
    }
    if (count > 0) {
      sceneCenter = sum * (1.0f / count);
      float maxDist = 0.0f;
      for (auto& [entity, t] : registry.transforms()) {
        if (!registry.lights().has(entity)) {
          slib::vec3 d{t.position.x - sceneCenter.x,
                       t.position.y - sceneCenter.y,
                       t.position.z - sceneCenter.z};
          float dist = std::sqrt(smath::dot(d, d));
          auto* mesh = registry.meshes().get(entity);
          float r = mesh ? mesh->radius * t.position.zoom : 0.0f;
          if (dist + r > maxDist) maxDist = dist + r;
        }
      }
      sceneRadius = std::max(maxDist, 1.0f);
    } else {
      sceneCenter = {0.0f, 0.0f, -400.0f};
      sceneRadius = 125.0f;
    }
  }
};

}  // namespace render3d
