#include <gtest/gtest.h>
#include <filesystem>
#include <render3d/ecs/entity.hpp>
#include <render3d/ecs/component_store.hpp>
#include <render3d/ecs/registry.hpp>
#include <render3d/ecs/transform_component.hpp>
#include <render3d/ecs/transform_system.hpp>
#include <render3d/ecs/light_component.hpp>
#include <render3d/ecs/light_system.hpp>
#include <render3d/ecs/shadow_system.hpp>
#include <render3d/ecs/render_component.hpp>

// ============================================================================
// Entity Tests
// ============================================================================


using namespace render3d;

TEST(EntityTest, NullEntityIsZero) {
    EXPECT_EQ(NULL_ENTITY, 0u);
}

TEST(EntityTest, GeneratorProducesUniqueIds) {
    EntityGenerator gen;
    Entity e1 = gen.create();
    Entity e2 = gen.create();
    Entity e3 = gen.create();
    EXPECT_NE(e1, NULL_ENTITY);
    EXPECT_NE(e2, NULL_ENTITY);
    EXPECT_NE(e3, NULL_ENTITY);
    EXPECT_NE(e1, e2);
    EXPECT_NE(e2, e3);
    EXPECT_NE(e1, e3);
}

TEST(EntityTest, GeneratorStartsAtOne) {
    EntityGenerator gen;
    EXPECT_EQ(gen.create(), 1u);
    EXPECT_EQ(gen.create(), 2u);
    EXPECT_EQ(gen.create(), 3u);
}

// ============================================================================
// ComponentStore Tests
// ============================================================================

TEST(ComponentStoreTest, AddAndGet) {
    ComponentStore<TransformComponent> store;
    TransformComponent t;
    t.position.x = 42.0f;

    store.add(1, t);
    TransformComponent* result = store.get(1);
    ASSERT_NE(result, nullptr);
    EXPECT_FLOAT_EQ(result->position.x, 42.0f);
}

TEST(ComponentStoreTest, GetNonExistent) {
    ComponentStore<TransformComponent> store;
    EXPECT_EQ(store.get(999), nullptr);
}

TEST(ComponentStoreTest, HasAndRemove) {
    ComponentStore<TransformComponent> store;
    TransformComponent t;

    store.add(1, t);
    EXPECT_TRUE(store.has(1));
    EXPECT_FALSE(store.has(2));

    store.remove(1);
    EXPECT_FALSE(store.has(1));
    EXPECT_EQ(store.get(1), nullptr);
}

TEST(ComponentStoreTest, Size) {
    ComponentStore<TransformComponent> store;
    TransformComponent t1, t2, t3;

    EXPECT_EQ(store.size(), 0u);
    store.add(1, t1);
    EXPECT_EQ(store.size(), 1u);
    store.add(2, t2);
    store.add(3, t3);
    EXPECT_EQ(store.size(), 3u);
    store.remove(2);
    EXPECT_EQ(store.size(), 2u);
}

TEST(ComponentStoreTest, Clear) {
    ComponentStore<TransformComponent> store;
    TransformComponent t1, t2;

    store.add(1, t1);
    store.add(2, t2);
    EXPECT_EQ(store.size(), 2u);

    store.clear();
    EXPECT_EQ(store.size(), 0u);
    EXPECT_FALSE(store.has(1));
    EXPECT_FALSE(store.has(2));
}

TEST(ComponentStoreTest, Iteration) {
    ComponentStore<TransformComponent> store;
    TransformComponent t1, t2, t3;
    t1.position.x = 1.0f;
    t2.position.x = 2.0f;
    t3.position.x = 3.0f;

    store.add(10, t1);
    store.add(20, t2);
    store.add(30, t3);

    float sum = 0.0f;
    for (auto& [entity, transform] : store) {
        sum += transform.position.x;
    }
    EXPECT_FLOAT_EQ(sum, 6.0f);
}

TEST(ComponentStoreTest, MutationThroughPointer) {
    ComponentStore<TransformComponent> store;
    TransformComponent t;
    t.position.x = 0.0f;

    store.add(1, t);
    store.get(1)->position.x = 99.0f;

    // Store owns data — mutation changes the store's copy
    EXPECT_FLOAT_EQ(store.get(1)->position.x, 99.0f);
    // Original is NOT modified (value was copied into store)
    EXPECT_FLOAT_EQ(t.position.x, 0.0f);
}

// ============================================================================
// Registry Tests
// ============================================================================

TEST(RegistryTest, CreateEntityProducesUniqueIds) {
    Registry reg;
    Entity e1 = reg.createEntity();
    Entity e2 = reg.createEntity();
    EXPECT_NE(e1, NULL_ENTITY);
    EXPECT_NE(e2, NULL_ENTITY);
    EXPECT_NE(e1, e2);
}

TEST(RegistryTest, TransformStoreIntegration) {
    Registry reg;
    Entity e = reg.createEntity();

    TransformComponent t;
    t.position.x = 10.0f;
    reg.transforms().add(e, t);

    EXPECT_TRUE(reg.transforms().has(e));
    EXPECT_FLOAT_EQ(reg.transforms().get(e)->position.x, 10.0f);
}

TEST(RegistryTest, DestroyEntityRemovesFromAllStores) {
    Registry reg;
    Entity e = reg.createEntity();

    TransformComponent t;
    LightComponent lc;
    RenderComponent ren;
    reg.transforms().add(e, t);
    reg.lights().add(e, lc);
    reg.renders().add(e, ren);
    EXPECT_TRUE(reg.transforms().has(e));
    EXPECT_TRUE(reg.lights().has(e));
    EXPECT_TRUE(reg.renders().has(e));

    reg.destroyEntity(e);
    EXPECT_FALSE(reg.transforms().has(e));
    EXPECT_FALSE(reg.lights().has(e));
    EXPECT_FALSE(reg.renders().has(e));
}

TEST(RegistryTest, ClearRemovesAllComponents) {
    Registry reg;
    TransformComponent t1, t2;
    LightComponent lc;
    RenderComponent ren1, ren2;

    Entity e1 = reg.createEntity();
    Entity e2 = reg.createEntity();
    reg.transforms().add(e1, t1);
    reg.transforms().add(e2, t2);
    reg.lights().add(e1, lc);
    reg.renders().add(e1, ren1);
    reg.renders().add(e2, ren2);

    EXPECT_EQ(reg.transforms().size(), 2u);
    EXPECT_EQ(reg.lights().size(), 1u);
    EXPECT_EQ(reg.renders().size(), 2u);
    reg.clear();
    EXPECT_EQ(reg.transforms().size(), 0u);
    EXPECT_EQ(reg.lights().size(), 0u);
    EXPECT_EQ(reg.renders().size(), 0u);
}

TEST(RegistryTest, SystemIterationPattern) {
    Registry reg;
    TransformComponent transforms[3];
    transforms[0].position.x = 100.0f;
    transforms[1].position.x = 200.0f;
    transforms[2].position.x = 300.0f;

    for (int i = 0; i < 3; ++i) {
        Entity e = reg.createEntity();
        reg.transforms().add(e, transforms[i]);
    }

    // Simulate a system iterating all transforms
    float sum = 0.0f;
    for (auto& [entity, transform] : reg.transforms()) {
        sum += transform.position.x;
    }
    EXPECT_FLOAT_EQ(sum, 600.0f);
}

// ============================================================================
// LightComponent Store Tests
// ============================================================================

TEST(RegistryTest, LightStoreAddAndGet) {
    Registry reg;
    Entity e = reg.createEntity();

    LightComponent lc;
    lc.light.intensity = 5.0f;
    reg.lights().add(e, lc);

    EXPECT_TRUE(reg.lights().has(e));
    ASSERT_NE(reg.lights().get(e), nullptr);
    EXPECT_FLOAT_EQ(reg.lights().get(e)->light.intensity, 5.0f);
}

TEST(RegistryTest, LightStoreOnlyForLightEntities) {
    Registry reg;
    Entity lightEntity = reg.createEntity();
    Entity nonLightEntity = reg.createEntity();

    TransformComponent t1, t2;
    LightComponent lc;
    reg.transforms().add(lightEntity, t1);
    reg.transforms().add(nonLightEntity, t2);
    reg.lights().add(lightEntity, lc);

    // Both have transforms
    EXPECT_TRUE(reg.transforms().has(lightEntity));
    EXPECT_TRUE(reg.transforms().has(nonLightEntity));

    // Only light entity has LightComponent
    EXPECT_TRUE(reg.lights().has(lightEntity));
    EXPECT_FALSE(reg.lights().has(nonLightEntity));
}

TEST(RegistryTest, LightStoreIteration) {
    Registry reg;
    LightComponent lc1, lc2;
    lc1.light.intensity = 10.0f;
    lc2.light.intensity = 20.0f;

    Entity e1 = reg.createEntity();
    Entity e2 = reg.createEntity();
    [[maybe_unused]] Entity e3 = reg.createEntity(); // non-light entity

    reg.lights().add(e1, lc1);
    reg.lights().add(e2, lc2);

    float sum = 0.0f;
    int count = 0;
    for (auto& [entity, lightComp] : reg.lights()) {
        sum += lightComp.light.intensity;
        count++;
    }
    EXPECT_EQ(count, 2);
    EXPECT_FLOAT_EQ(sum, 30.0f);
}

TEST(RegistryTest, LightStoreMutationThroughPointer) {
    Registry reg;
    Entity e = reg.createEntity();

    LightComponent lc;
    lc.light.intensity = 1.0f;
    reg.lights().add(e, lc);

    // Modify through registry pointer
    reg.lights().get(e)->light.intensity = 42.0f;

    // Store owns data — mutation changes the store's copy
    EXPECT_FLOAT_EQ(reg.lights().get(e)->light.intensity, 42.0f);
    // Original is NOT modified (value was copied into store)
    EXPECT_FLOAT_EQ(lc.light.intensity, 1.0f);
}

// ============================================================================
// System Tests — TransformSystem batch functions
// ============================================================================

TEST(TransformSystemTest, UpdateAllTransforms) {
    ComponentStore<TransformComponent> store;
    TransformComponent t1, t2;
    t1.position.x = 10.0f;
    t1.position.zoom = 2.0f;
    t2.position.y = 20.0f;

    store.add(1, t1);
    store.add(2, t2);

    TransformSystem::updateAllTransforms(store);

    // Both transforms should have non-identity modelMatrices
    auto* r1 = store.get(1);
    auto* r2 = store.get(2);
    ASSERT_NE(r1, nullptr);
    ASSERT_NE(r2, nullptr);

    // t1: translated to x=10, scaled by 2 — translation lives in row 0, col 3
    EXPECT_FLOAT_EQ(r1->modelMatrix.data[3], 10.0f);
    // t2: translated to y=20 — translation lives in row 1, col 3
    EXPECT_FLOAT_EQ(r2->modelMatrix.data[7], 20.0f);
}

TEST(TransformSystemTest, UpdateAllOrbits) {
    ComponentStore<TransformComponent> store;

    // Orbiting transform
    TransformComponent orbiting;
    orbiting.position.x = 0.0f;
    TransformSystem::enableCircularOrbit(orbiting, {0, 0, 0}, 100.0f, {0, 1, 0}, 1.0f, 0.0f);
    store.add(1, orbiting);

    // Non-orbiting transform
    TransformComponent stationary;
    stationary.position.x = 42.0f;
    store.add(2, stationary);

    TransformSystem::updateAllOrbits(store, 0.1f);

    // Orbiting one should have moved
    auto* o = store.get(1);
    ASSERT_NE(o, nullptr);
    EXPECT_TRUE(o->orbit.enabled);
    // Phase should have advanced from 0
    EXPECT_GT(o->orbit.phase, 0.0f);

    // Stationary one should be unchanged
    auto* s = store.get(2);
    ASSERT_NE(s, nullptr);
    EXPECT_FALSE(s->orbit.enabled);
    EXPECT_FLOAT_EQ(s->position.x, 42.0f);
}

// ============================================================================
// System Tests — LightSystem
// ============================================================================

TEST(LightSystemTest, SyncPositions) {
    Registry reg;
    Entity e = reg.createEntity();

    TransformComponent t;
    t.position.x = 100.0f;
    t.position.y = 200.0f;
    t.position.z = 300.0f;
    reg.transforms().add(e, t);

    LightComponent lc;
    lc.light.position = {0.0f, 0.0f, 0.0f};
    reg.lights().add(e, lc);

    LightSystem::syncPositions(reg);

    auto* light = reg.lights().get(e);
    ASSERT_NE(light, nullptr);
    EXPECT_FLOAT_EQ(light->light.position.x, 100.0f);
    EXPECT_FLOAT_EQ(light->light.position.y, 200.0f);
    EXPECT_FLOAT_EQ(light->light.position.z, 300.0f);
}

TEST(LightSystemTest, SyncPositionsMultipleLights) {
    Registry reg;
    Entity e1 = reg.createEntity();
    Entity e2 = reg.createEntity();

    TransformComponent t1;
    t1.position.x = 10.0f;
    reg.transforms().add(e1, t1);

    TransformComponent t2;
    t2.position.x = 20.0f;
    reg.transforms().add(e2, t2);

    LightComponent lc1, lc2;
    reg.lights().add(e1, lc1);
    reg.lights().add(e2, lc2);

    LightSystem::syncPositions(reg);

    EXPECT_FLOAT_EQ(reg.lights().get(e1)->light.position.x, 10.0f);
    EXPECT_FLOAT_EQ(reg.lights().get(e2)->light.position.x, 20.0f);
}

TEST(ShadowSystemTest, EnsureShadowMaps) {
    ComponentStore<ShadowComponent> store;
    ComponentStore<LightComponent> lights;
    ShadowComponent sc1, sc2;
    store.add(1, sc1);
    store.add(2, sc2);

    // Neither should have a shadow map yet
    EXPECT_EQ(store.get(1)->shadowMap, nullptr);
    EXPECT_EQ(store.get(2)->shadowMap, nullptr);

    ShadowSystem::ensureShadowMaps(store, lights, 0);

    // Both should now have shadow maps
    EXPECT_NE(store.get(1)->shadowMap, nullptr);
    EXPECT_NE(store.get(2)->shadowMap, nullptr);
}

TEST(ShadowSystemTest, EnsureShadowMapsIdempotent) {
    ComponentStore<ShadowComponent> store;
    ComponentStore<LightComponent> lights;
    ShadowComponent sc;
    store.add(1, sc);

    ShadowSystem::ensureShadowMaps(store, lights, 0);

    auto* firstMap = store.get(1)->shadowMap.get();
    ASSERT_NE(firstMap, nullptr);

    // Calling again should not create a new map
    ShadowSystem::ensureShadowMaps(store, lights, 0);
    EXPECT_EQ(store.get(1)->shadowMap.get(), firstMap);
}

// ============================================================================
// ============================================================================
// System Tests — TransformSystem rotation (formerly RotationSystem)
// ============================================================================

TEST(RotationSystemTest, UpdateAll) {
    ComponentStore<TransformComponent> store;
    TransformComponent t;
    t.position.xAngle = 0.0f;
    t.position.yAngle = 0.0f;
    t.autoRotate = true;
    t.incXangle = 5.0f;
    t.incYangle = 10.0f;
    store.add(1, t);

    TransformSystem::updateAllRotations(store);

    auto* result = store.get(1);
    ASSERT_NE(result, nullptr);
    EXPECT_FLOAT_EQ(result->position.xAngle, 5.0f);
    EXPECT_FLOAT_EQ(result->position.yAngle, 10.0f);
}

TEST(RotationSystemTest, DisabledSkipped) {
    ComponentStore<TransformComponent> store;
    TransformComponent t;
    t.position.xAngle = 0.0f;
    t.autoRotate = false;
    t.incXangle = 5.0f;
    store.add(1, t);

    TransformSystem::updateAllRotations(store);

    EXPECT_FLOAT_EQ(store.get(1)->position.xAngle, 0.0f);
}

TEST(RotationSystemTest, MultipleEntities) {
    ComponentStore<TransformComponent> store;
    TransformComponent t1, t2;
    t1.position.xAngle = 0.0f;
    t1.autoRotate = true;
    t1.incXangle = 1.0f;
    t2.position.xAngle = 100.0f;
    t2.autoRotate = true;
    t2.incXangle = 2.0f;
    store.add(1, t1);
    store.add(2, t2);

    TransformSystem::updateAllRotations(store);

    EXPECT_FLOAT_EQ(store.get(1)->position.xAngle, 1.0f);
    EXPECT_FLOAT_EQ(store.get(2)->position.xAngle, 102.0f);
}

// ============================================================================
// RenderComponent Store Tests
// ============================================================================

TEST(RenderComponentTest, StoreAndRetrieve) {
    ComponentStore<RenderComponent> store;
    RenderComponent rc;
    rc.shading = Shading::Phong;

    store.add(1, rc);
    auto* result = store.get(1);
    ASSERT_NE(result, nullptr);
    EXPECT_EQ(result->shading, Shading::Phong);
}

TEST(RenderComponentTest, DefaultShading) {
    RenderComponent rc;
    EXPECT_EQ(rc.shading, Shading::Flat);
}

TEST(RenderComponentTest, MutationThroughPointer) {
    ComponentStore<RenderComponent> store;
    RenderComponent rc;
    rc.shading = Shading::Wireframe;

    store.add(1, rc);
    store.get(1)->shading = Shading::Phong;

    EXPECT_EQ(store.get(1)->shading, Shading::Phong);
    // Original unchanged
    EXPECT_EQ(rc.shading, Shading::Wireframe);
}

TEST(RenderComponentTest, RegistryIntegration) {
    Registry reg;
    Entity e = reg.createEntity();

    RenderComponent rc;
    rc.shading = Shading::TexturedPhong;
    reg.renders().add(e, rc);

    EXPECT_TRUE(reg.renders().has(e));
    EXPECT_EQ(reg.renders().get(e)->shading, Shading::TexturedPhong);
}

// ============================================================================
// Regression tests for renderer fixes
// ============================================================================

#include <render3d/camera.hpp>
#include <render3d/clipping.hpp>
#include <render3d/effects/vertex_types.hpp>
#include <render3d/texture.hpp>

TEST(ComponentStoreTest, AddReplacesExistingComponent) {
    ComponentStore<int> store;
    store.add(1, 10);
    store.add(1, 20);
    EXPECT_EQ(store.size(), 1u);
    EXPECT_EQ(*store.get(1), 20);
}

TEST(LightTest, AttenuationExcludesIntensity) {
    Light directional(LightType::Directional, {1, 1, 1}, 4.0f);
    EXPECT_FLOAT_EQ(directional.getAttenuation({0, 0, 0}), 1.0f);

    Light point(LightType::Point, {1, 1, 1}, 4.0f);
    point.position = {0, 0, 0};
    point.radius = 10.0f;
    EXPECT_FLOAT_EQ(point.getAttenuation({0, 0, 0}), 1.0f);
    EXPECT_FLOAT_EQ(point.getAttenuation({10, 0, 0}), 0.5f);
}

TEST(LightTest, DirectionIsTravelDirectionForAllTypes) {
    // A light travelling straight down lights surfaces from above.
    Light directional(LightType::Directional);
    directional.direction = {0, -1, 0};
    slib::vec3 toLight = directional.getDirection({0, 0, 0});
    EXPECT_NEAR(toLight.y, 1.0f, 1e-6f);

    Light spot(LightType::Spot);
    spot.position = {0, 10, 0};
    spot.direction = {0, -1, 0};
    EXPECT_GT(spot.getAttenuation({0, 0, 0}), 0.0f);  // inside the cone below
    EXPECT_FLOAT_EQ(spot.getAttenuation({0, 20, 0}), 0.0f); // behind the spot
}

TEST(CameraTest, SetOrbitFromCurrentAtTargetKeepsParameters) {
    Camera cam;
    cam.pos = {0, 0, 0};
    cam.orbitTarget = {0, 0, 0};
    cam.orbitRadius = 5.0f;
    cam.setOrbitFromCurrent();
    EXPECT_FLOAT_EQ(cam.orbitRadius, 5.0f);
    EXPECT_FALSE(std::isnan(cam.orbitElevation));
}

TEST(CameraTest, ApplyOrbitClampsStoredElevationAndClearsRoll) {
    Camera cam;
    cam.orbitRadius = 10.0f;
    cam.orbitElevation = 5.0f;
    cam.roll = 0.3f;
    cam.applyOrbit();
    EXPECT_LE(cam.orbitElevation, Camera::kMaxOrbitElevation);
    EXPECT_FLOAT_EQ(cam.roll, 0.0f);
}

TEST(TextureTest, NearestCoversTexelsUniformly) {
    // 2x1 texture: left texel black, right texel white.
    Texture tex{2, 1, {0, 0, 0, 255, 255, 255, 255, 255}};
    float r, g, b;
    tex.sampleNearest(0.49f, 0.0f, r, g, b);
    EXPECT_FLOAT_EQ(r, 0.0f);
    tex.sampleNearest(0.51f, 0.0f, r, g, b);
    EXPECT_FLOAT_EQ(r, 255.0f);
}

TEST(TextureTest, BilinearStaysWithinTexelRangeAtEdges) {
    Texture tex{2, 2, {0, 0, 0, 255, 255, 255, 255, 255,
                       0, 0, 0, 255, 255, 255, 255, 255}};
    tex.setFilter(TextureFilter::BILINEAR);
    for (float u : {0.0f, 0.01f, 0.5f, 0.99f}) {
        float r, g, b;
        tex.sample(u, 0.5f, r, g, b);
        EXPECT_GE(r, 0.0f);
        EXPECT_LE(r, 255.0f);
    }
}

TEST(ClippingTest, DepthOnlyPolygonClipsWithoutMaterial) {
    using V = vertex::Shadow;
    V a, b, c;
    a.clip = {-2.0f, 0.0f, 0.0f, 1.0f}; // outside the left plane
    b.clip = {0.5f, 0.0f, 0.0f, 1.0f};
    c.clip = {0.5f, 0.5f, 0.0f, 1.0f};
    Polygon<V> poly({a, b, c}, {0, 0, 1});
    Polygon<V> clipped = ClipCullPolygon(poly);
    EXPECT_EQ(clipped.material, nullptr);
    EXPECT_EQ(clipped.points.size(), 4u);
}

TEST(TransformSystemTest, RotationIsFrameRateIndependent) {
    ComponentStore<TransformComponent> a, b;
    TransformComponent t;
    t.autoRotate = true;
    t.incYangle = 1.0f;
    a.add(1, t);
    b.add(1, t);
    TransformSystem::updateAllRotations(a, 1.0f / 30.0f);
    TransformSystem::updateAllRotations(b, 1.0f / 60.0f);
    TransformSystem::updateAllRotations(b, 1.0f / 60.0f);
    EXPECT_NEAR(a.get(1)->position.yAngle, b.get(1)->position.yAngle, 1e-4f);
}
