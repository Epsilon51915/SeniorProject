#pragma once

#include "Math.hpp"
#include "RenderCoreV2.hpp"
#include "BumpAlloc.hpp"
#include "RootPointer.h"

#include <cassert>
#include <limits>
#include <memory>
#include <vector>

inline size_t globalComponentCounter = 0;

template<typename T>
size_t GetComponentID() {
    static size_t id = globalComponentCounter++;
    return id;
}

using entity = size_t;
inline constexpr entity NULL_ENTITY = std::numeric_limits<entity>::max();

struct ComponentStorageBase {
    virtual ~ComponentStorageBase() {}
    virtual size_t element_size() { return 0; }

    virtual void* Get(size_t index) = 0;
    virtual void* GetOrAllocate(size_t index) = 0;
};

template<typename Tcomponent>
struct ComponentStorage : public ComponentStorageBase, std::vector<Tcomponent> {
    using std::vector<Tcomponent>::vector;

    size_t element_size() override { return sizeof(Tcomponent); }

    void* Get(size_t index) override {
        return &this->at(index);
    }

    void* GetOrAllocate(size_t index) override {
        if (this->size() <= index)
            this->resize(index + 1);
        return Get(index);
    }
};

struct Context {
    std::vector<std::vector<bool>> entityMasks;
    std::vector<std::shared_ptr<ComponentStorageBase>> storages = { nullptr };
    std::vector<bool> alive;
    std::vector<entity> freeEntities;

    template<typename Tcomponent>
    ComponentStorageBase& GetStorage() {
        size_t id = GetComponentID<Tcomponent>();
        if (storages.size() <= id)
            storages.resize(id + 1, nullptr);
        if (!storages[id] || storages[id]->element_size() == 0)
            storages[id] = std::make_shared<ComponentStorage<Tcomponent>>();
        return *storages[id];
    }

    entity CreateEntity() {
        entity e;
        if (!freeEntities.empty()) {
            e = freeEntities.back();
            freeEntities.pop_back();
            alive[e] = true;
        }
        else {
            e = entityMasks.size();
            entityMasks.emplace_back(std::vector<bool>{false});
            alive.push_back(true);
        }
        return e;
    }

    bool IsAlive(entity e) const {
        return e < alive.size() && alive[e];
    }

    template<typename Tcomponent>
    void RemoveComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        if (e < entityMasks.size() && id < entityMasks[e].size()) {
            entityMasks[e][id] = false;
        }
    }

    template<typename Tcomponent>
    Tcomponent& AddComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        auto& mask = entityMasks[e];
        if (mask.size() <= id)
            mask.resize(id + 1, false);
        mask[id] = true;
        return *(Tcomponent*)GetStorage<Tcomponent>().GetOrAllocate(e);
    }

    template<typename Tcomponent>
    Tcomponent& GetComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        assert(HasComponent<Tcomponent>(e));
        return *(Tcomponent*)GetStorage<Tcomponent>().Get(e);
    }

    template<typename Tcomponent>
    bool HasComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        return entityMasks.size() > e && entityMasks[e].size() > id && entityMasks[e][id];
    }
};

struct Hierarchy {
    entity parent = NULL_ENTITY;
    entity firstChild = NULL_ENTITY;
    entity prevSibling = NULL_ENTITY;
    entity nextSibling = NULL_ENTITY;
};

// Update transform struct with modifiable values
struct Transform {
    float3 position{ 0.0f, 0.0f, 0.0f };
    float3 rotation{ 0.0f, 0.0f, 0.0f }; // Euler angles in radians (x, y, z)
    float3 scale{ 1.0f, 1.0f, 1.0f };

    float4x4 local = math::identity4x4();
    float4x4 world = math::identity4x4();
    bool dirty = true;
};

struct Model {
    core::GpuCpuRange<CubeVertex> vertices{};
    core::GpuCpuRange<uint16_t> indices{};
    uint32_t indexCount = 0;
    core::IndexType indexType = core::IndexType::uint16_t;
    core::PSO* pso = nullptr;
    float4 color{ 1.0f, 0.0f, 1.0f, 1.0f };
    float brightness = { 1.0f }; // Michael Changes
};

struct Scene {
    Context ctx;
    entity root = NULL_ENTITY;
};

void removeParent(Context& ctx, entity child);
void setParent(Context& ctx, entity child, entity parent);
void destroyEntity(Context& ctx, entity e);

void UpdateTransformsRecursive(Context& ctx, entity e, const float4x4& parentWorld);
void UpdateAllTransforms(Context& ctx);
void RenderModels(Context& ctx, core::CommandBuffer* commands, core::BumpAllocator& frameData,
    const float4x4& viewProj, core::PSO* defaultPSO);

Scene createScene(const core::GpuCpuRange<CubeVertex>& cubeVerts,
    const core::GpuCpuRange<uint16_t>& cubeInds,
    uint32_t cubeIndexCount);

void setPosition(Context& ctx, entity e, float3 pos);
void translate(Context& ctx, entity e, float3 delta);
void setRotation(Context& ctx, entity e, float3 eulerRadians);
void rotate(Context& ctx, entity e, float3 deltaRadians);
void setScale(Context& ctx, entity e, float3 scale);
void setColor(Context& ctx, entity e, float4 color);
void setBrightness(Context& ctx, entity e, float brightness); // Michael Changes