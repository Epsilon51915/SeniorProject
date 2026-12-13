#pragma once

#include "Math.hpp"
#include "RenderCoreV2.hpp"
#include "BumpAlloc.hpp"
#include "RootPointer.h"

#include <cassert>
#include <limits>
#include <memory>
#include <vector>

inline size_t globalComponentCounter = 0; // inline prevents multiple-definition linker errors

template<typename T>
size_t GetComponentID() {
    static size_t id = globalComponentCounter++;
    return id;
}

using entity = size_t;
inline constexpr entity NULL_ENTITY = std::numeric_limits<entity>::max();

struct ComponentStorageBase { /* ... */ };

template<typename Tcomponent>
struct ComponentStorage : public ComponentStorageBase, std::vector<Tcomponent> { /* ... */ };

struct Context { /* ... all fields & template methods ... */ };

struct Hierarchy { /* ... */ };
struct Transform { /* ... */ };
struct Model { /* ... */ };
struct Scene { /* ... */ };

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