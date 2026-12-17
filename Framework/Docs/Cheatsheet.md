# Three Halves of a Whole Cheatsheet

## Objective
This file is a MARKDOWN file with documentation for a lot of the user-facing functions within our graphics API. 
The descriptions of the user functions should closely parallel those of ECS-Cheatsheet.html.

## Modules

### ECS Context

``` C++
size_t GetComponentID<T>() // Get a components runtime ID (this is auto-assigned to a component when it is first used.)

entity Context::CreateEntity() // Creates a new entity, and returns the entity ID. (If an unused entity slot exists, recycle that before using a new slot.)

bool Context::IsAlive(entity e) const // Check whether a given entity is active or not

void destroyEntity(Context &ctx, entity e) // Destroys an entity that is no longer intended to be used. Detatches from parents/sibling/child hierarchies (if applicable)

Tcomponent& Context::AddComponent<Tcomponent>(entity e) // Adds a component to entity 'e', returning a reference to the added component.

Tcomponent& Context::GetComponent<Tcomponent>(entity e) // Return a reference to a given component that is attached to entity 'e'

bool Context::HasComponent<Tcomponent>(entity e) // Check if entity 'e' has the given component

bool Context::RemoveComponent<Tcomponent>(entity e) // Removes the given component from entity 'e'
```
### ECS Hierarchy

``` C++
void setParent(Context &ctx, entity child, entity parent) // Attach the child entity to the parent entity (adds Hierarchy components to parent/child if necessary.)

void removeParent(Context &ctx, entity child) // Detatch child from parent, fix parent/siblings first child/prevsibling/nextsibling tags as necessary.
```
### ECS Transform

``` C++
void setPosition(Context &ctx, entity e, float3 pos) // Sets the position of an entity 'e', provided that entity has a Transform component

void setRotation(Context &ctx, entity e, float3 eulerRadians) // Sets the rotation of an entity 'e', provided that entity has a Transform component

void setScale(Context &ctx, entity e, float3 scale) // Sets the scale of an entity 'e', provided that entity has a Transform component

void translate(Context &ctx, entity e, float3 delta) // Updates the position of an entity 'e', provided that entity has a Transform component

void setPosition(Context &ctx, entity e, float3 deltaRadians) // Updates the rotation of an entity 'e', provided that entity has a Transform component

// Matrix Systems
void UpdateAllTransforms(Context &ctx) // Rebuilds local matrices and propagate all world transforms from roots down

void UpdateTransformsRecursive(Context &ctx, entity e, const float4x4 &parentWorld) // Recompute local T*R*S
```
### ECS Render

``` C++
void RenderModels(Context &ctx, CommandBuffer* commands, BumpAllocator &frameData, const float4x4 &viewProj, PSO* defaultPSO) // Bind PSO, upload CubeRootArguments, and draw all alive models

void setColor(Context &ctx, entity e, float4 color) // Sets the color of the model in entity 'e'. color is in RGBA format (0.0f .. 1.0f)

void Renderer::init() // Initialisation, sets up GLFW window, Vulkan device, shaders, defaultPSO, command pools, dataHeap

void Renderer::run(Context &ecs, UpdateFn &&onUpdate) // Run loop. Poll input, invoke onUpdate, UpdateAllTransforms, and RenderModels

void Renderer::cleanup() // Destroy Vulkan resources and GLFW window
```
### ECS Scene

``` C++
Scene createScene(const GpuCpuRange<CubeVertex>& cubeVerts, const GpuCpuRange<uint16_t>& cubeInds, uint32_t cubeIndexCount) // Creates sample scene struct with cube model.
```
### Provided components (structs)
``` C++
// Provided types and constants
using entity = size_t

constexpr entity NULL_ENTITY = std::numeric_limits<entity>::max()

// Provided component structs
struct Context{ entityMasks, storages, alive, freeEntities }

struct Hierarchy{ parent, firstChild, prevSibling, nextSibling }

struct Transform{ position, rotation, scale, local, world, dirty }

struct Model{ vertices, indices, indexCount, indexType, pso, color }

struct Scene{ ctx, root }

struct CubeRootArguments{ vertices, root_alignment_padding0[2], transform, color }
```
