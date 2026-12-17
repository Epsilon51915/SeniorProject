#include "ECS.h"

#include <algorithm>

using namespace core;

void removeParent(Context& ctx, entity child)
{
    if (!ctx.HasComponent<Hierarchy>(child)) return;

    auto& childHierarchy = ctx.GetComponent<Hierarchy>(child);
    if (childHierarchy.parent == NULL_ENTITY) return;

    entity parent = childHierarchy.parent;
    entity prevSibling = childHierarchy.prevSibling;
    entity nextSibling = childHierarchy.nextSibling;

    if (prevSibling != NULL_ENTITY)
    {
        ctx.GetComponent<Hierarchy>(prevSibling).nextSibling = nextSibling;
    }
    else
    {
        ctx.GetComponent<Hierarchy>(parent).firstChild = nextSibling;
    }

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
    if (child == parent) return;

    for (entity p = parent; p != NULL_ENTITY; )
    {
        if (p == child) return;
        p = ctx.HasComponent<Hierarchy>(p) ? ctx.GetComponent<Hierarchy>(p).parent : NULL_ENTITY;
    }

    if (!ctx.HasComponent<Hierarchy>(child)) ctx.AddComponent<Hierarchy>(child);
    removeParent(ctx, child);

    if (parent == NULL_ENTITY) return;
    if (!ctx.HasComponent<Hierarchy>(parent)) ctx.AddComponent<Hierarchy>(parent);

    auto& parentHierarchy = ctx.GetComponent<Hierarchy>(parent);
    auto& childHierarchy = ctx.GetComponent<Hierarchy>(child);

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

void UpdateTransformsRecursive(Context& ctx, entity e, const float4x4& parentWorld) {
    float4x4 world = parentWorld;
    if (ctx.HasComponent<Transform>(e)) {
        auto& t = ctx.GetComponent<Transform>(e);
        if (t.dirty) {
            const float4x4 T = math::translation(t.position);
            const float4x4 R = math::rotation_z(t.rotation.z)
                * math::rotation_y(t.rotation.y)
                * math::rotation_x(t.rotation.x);
            const float4x4 S = math::scale(t.scale);
            t.local = T * R * S;
            t.dirty = false;
        }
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
            .color = model.color,
            .brightness = model.brightness, // Michael Changes
        };

        drawIndexed(commands, root.gpu, gpu_range(model.indices), model.indexType, model.indexCount);
    }
}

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

// Base functions for model setup
void setPosition(Context& ctx, entity e, float3 pos) {
    auto& t = ctx.GetComponent<Transform>(e);
    t.position = pos;
    t.dirty = true;
}

void translate(Context& ctx, entity e, float3 delta) {
    auto& t = ctx.GetComponent<Transform>(e);
    t.position = t.position + delta;
    t.dirty = true;
}

void setRotation(Context& ctx, entity e, float3 eulerRadians) {
    auto& t = ctx.GetComponent<Transform>(e);
    t.rotation = eulerRadians;
    t.dirty = true;
}

void rotate(Context& ctx, entity e, float3 deltaRadians) {
    auto& t = ctx.GetComponent<Transform>(e);
    t.rotation = t.rotation + deltaRadians;
    t.dirty = true;
}

void setScale(Context& ctx, entity e, float3 scale) {
    auto& t = ctx.GetComponent<Transform>(e);
    t.scale = scale;
    t.dirty = true;
}

void setColor(Context& ctx, entity e, float4 color) {
    ctx.GetComponent<Model>(e).color = color;
}
// Michael Changes
void setBrightness(Context& ctx, entity e, float brightness) {
    ctx.GetComponent<Model>(e).brightness = brightness;
}