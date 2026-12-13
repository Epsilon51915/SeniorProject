#include "ECS.h"
#include "Math.hpp"
#include "RenderCoreV2.hpp"
#include "BumpAlloc.hpp"
#include "RootPointer.h"

#include <algorithm>
#include <cassert>
#include <limits>
#include <memory>
#include <vector>

using namespace core;
// Basic boiler plate code for ECS

size_t globalComponentCounter = 0;
template<typename T>
size_t GetComponentID(/* T reference = {} */) {
	static size_t id = globalComponentCounter++;
	return id;
}

using entity = size_t;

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

// Context is list of all entities
struct Context {
    std::vector<std::vector<bool>> entityMasks;
    std::vector<std::shared_ptr<ComponentStorageBase>> storages = { nullptr };

    template<typename Tcomponent>
    ComponentStorageBase& GetStorage() {
        size_t id = GetComponentID<Tcomponent>();
        if (storages.size() <= id)
            storages.insert(
                storages.end(),
                std::max<int64_t>(id - storages.size(), 1),
                nullptr
            );
        if (!storages[id] || storages[id]->element_size() == 0)
            storages[id] = std::make_shared<ComponentStorage<Tcomponent>>();
        return *storages[id];
    }

    std::vector<bool> alive;
    std::vector<entity> freeEntities;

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

    // remove entities? possibly not necessary since users will be creating entities on their own

    // Add component to entity e
    template<typename Tcomponent>
    Tcomponent& AddComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        auto& mask = entityMasks[e];
        if (mask.size() <= id)
            mask.resize(id + 1, false);
        mask[id] = true;
        return *(Tcomponent*)GetStorage<Tcomponent>().GetOrAllocate(e);
    }

    // Get component from entity e
    template<typename Tcomponent>
    Tcomponent& GetComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        assert(HasComponent<Tcomponent>(e));
        return *(Tcomponent*)GetStorage<Tcomponent>().Get(e);
    }

    // Check if entity e has component
    template<typename Tcomponent>
    bool HasComponent(entity e) {
        size_t id = GetComponentID<Tcomponent>();
        return entityMasks.size() > e && entityMasks[e].size() > id && entityMasks[e][id];
    }
};

// Allows for null entity creation for blank component templates, as seen below
inline constexpr entity NULL_ENTITY = std::numeric_limits<entity>::max();

// Basic hierarchy for scene trees, allowing for parent, children, and sibling entities.
struct Hierarchy {
    entity parent = NULL_ENTITY;
    entity firstChild = NULL_ENTITY;
    entity prevSibling = NULL_ENTITY;
    entity nextSibling = NULL_ENTITY;
};

void removeParent(Context& ctx, entity child)
{
    //Only operate on an entity that has a hierarchy component
    if (!ctx.HasComponent<Hierarchy>(child)) return;

    auto& childHierarchy = ctx.GetComponent<Hierarchy>(child);
    if (childHierarchy.parent == NULL_ENTITY) return;

    entity parent = childHierarchy.parent;
    entity prevSibling = childHierarchy.prevSibling;
    entity nextSibling = childHierarchy.nextSibling;

    // connect next and prev siblings
    if (prevSibling != NULL_ENTITY)
    {
        ctx.GetComponent<Hierarchy>(prevSibling).nextSibling = nextSibling;
    }
    else
    {
        ctx.GetComponent<Hierarchy>(parent).firstChild = nextSibling;
    }

    // connect prev and next (backwards!)
    if (nextSibling != NULL_ENTITY)
    {
        ctx.GetComponent<Hierarchy>(nextSibling).prevSibling = prevSibling;
    }

    childHierarchy.parent = NULL_ENTITY;
    childHierarchy.prevSibling = NULL_ENTITY;
    childHierarchy.nextSibling = NULL_ENTITY;
}

void setParent(Context& ctx, entity child, entity parent)
{
    if (child == parent) return; // Dont let a child be it's own parent (grandfather paradox? father paradox?)

    for (entity p = parent; p != NULL_ENTITY; )
    {
        if (p == child) return; //Uncle paradox maybe?
        p = ctx.HasComponent<Hierarchy>(p) ? ctx.GetComponent<Hierarchy>(p).parent : NULL_ENTITY;
    }

    // Make sure child and parent have hierarchy component
    if (!ctx.HasComponent<Hierarchy>(child)) ctx.AddComponent<Hierarchy>(child);
    if (!ctx.HasComponent<Hierarchy>(parent)) ctx.AddComponent<Hierarchy>(parent);

    // Removes the current parent from child, if child currently has a parent
    removeParent(ctx, child);

    auto& parentHierarchy = ctx.GetComponent<Hierarchy>(parent);
    auto& childHierarchy = ctx.GetComponent<Hierarchy>(child);

    // Places new entites at the front of the list
    entity oldFirstChild = parentHierarchy.firstChild;
    childHierarchy.parent = parent;
    childHierarchy.prevSibling = NULL_ENTITY;
    childHierarchy.nextSibling = oldFirstChild;

    if (oldFirstChild != NULL_ENTITY)
    {
        ctx.GetComponent<Hierarchy>(oldFirstChild).prevSibling = child;
    }

    parentHierarchy.firstChild = child;
}

void destroyEntity(Context& ctx, entity e) {
    if (!ctx.IsAlive(e)) return;

    if (ctx.HasComponent<Hierarchy>(e)) {
        removeParent(ctx, e);

        // Recursively destroy children
        entity child = ctx.GetComponent<Hierarchy>(e).firstChild;
        while (child != NULL_ENTITY) {
            entity next = ctx.GetComponent<Hierarchy>(child).nextSibling;
            destroyEntity(ctx, child);
            child = next;
        }
    }

    std::fill(ctx.entityMasks[e].begin(), ctx.entityMasks[e].end(), false);
    ctx.alive[e] = false;
    ctx.freeEntities.push_back(e);
}


/***************************************************************
*
*
*       Generic components/systems for graphics use
*           (Users may still make their own entities/components
*
****************************************************************/

struct Transform {
    float4x4 local = math::identity4x4();
    float4x4 world = math::identity4x4();
};

struct Model {
    GpuCpuRange<CubeVertex> vertices{};
    GpuCpuRange<uint16_t> indices{};
    uint32_t indexCount = 0;
    IndexType indexType = IndexType::uint16_t;
    PSO* pso = nullptr; // lets different models use different shaders
};



void UpdateTransformsRecursive(Context& ctx, entity e, const float4x4& parentWorld) {
    float4x4 world = parentWorld;
    if (ctx.HasComponent<Transform>(e)) {
        auto& t = ctx.GetComponent<Transform>(e);
        t.world = parentWorld * t.local;
        world = t.world;
    }

    if (!ctx.HasComponent<Hierarchy>(e)) return;
    entity child = ctx.GetComponent<Hierarchy>(e).firstChild;
    while (child != NULL_ENTITY) {
        UpdateTransformsRecursive(ctx, child, world);
        child = ctx.GetComponent<Hierarchy>(child).nextSibling;
    }
}

void UpdateAllTransforms(Context& ctx) {
    const float4x4 identity = math::identity4x4();
    for (entity e = 0; e < ctx.entityMasks.size(); ++e) {
        if (!ctx.IsAlive(e)) continue;
        // Start only from root entities (no Hierarchy, or parent == NULL_ENTITY)
        if (!ctx.HasComponent<Hierarchy>(e) || ctx.GetComponent<Hierarchy>(e).parent == NULL_ENTITY) {
            UpdateTransformsRecursive(ctx, e, identity);
        }
    }
}

void RenderModels(Context& ctx, CommandBuffer* commands, BumpAllocator& frameData,
    const float4x4& viewProj, PSO* defaultPSO) {
    for (entity e = 0; e < ctx.entityMasks.size(); ++e) {
        if (!ctx.IsAlive(e)) continue;
        if (!ctx.HasComponent<Model>(e) || !ctx.HasComponent<Transform>(e)) continue;

        const auto& model = ctx.GetComponent<Model>(e);
        const auto& transform = ctx.GetComponent<Transform>(e);

        bindPSO(commands, model.pso ? model.pso : defaultPSO);

        const GpuCpuRange<CubeRootArguments> root = frameData.allocate<CubeRootArguments>();
        *root.cpu = {
            .vertices = model.vertices.gpu,
            .transform = viewProj * transform.world,
        };

        drawIndexed(commands, root.gpu, gpu_range(model.indices), model.indexType, model.indexCount);
    }
}


/***********************************************
*
*
*       Scene Hierarchies
*
*
***********************************************/

struct Scene {
    Context ctx;
    entity root = NULL_ENTITY;
};

Scene createScene(const GpuCpuRange<CubeVertex>& cubeVerts,
    const GpuCpuRange<uint16_t>& cubeInds,
    uint32_t cubeIndexCount) {
    Scene scene;
    scene.root = scene.ctx.CreateEntity();
    scene.ctx.AddComponent<Transform>(scene.root);

    entity parentCube = scene.ctx.CreateEntity();
    auto& parentT = scene.ctx.AddComponent<Transform>(parentCube);
    parentT.local = math::translation(float3{ 0.0f, 0.0f, 0.0f });
    auto& parentM = scene.ctx.AddComponent<Model>(parentCube);
    parentM.vertices = cubeVerts;
    parentM.indices = cubeInds;
    parentM.indexCount = cubeIndexCount;
    setParent(scene.ctx, parentCube, scene.root);

    entity childCube = scene.ctx.CreateEntity();
    auto& childT = scene.ctx.AddComponent<Transform>(childCube);
    childT.local = math::translation(float3{ 3.0f, 0.0f, 0.0f });
    auto& childM = scene.ctx.AddComponent<Model>(childCube);
    childM.vertices = cubeVerts;
    childM.indices = cubeInds;
    childM.indexCount = cubeIndexCount;
    setParent(scene.ctx, childCube, parentCube);

    return scene;
}