#include "ECS.h"

#include <memory>
#include <vector>
#include <limits>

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

    entity CreateEntity() {
        entity e = entityMasks.size();
        entityMasks.emplace_back(std::vector<bool>{false});
        return e;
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

    // Make sure child has hierarchy component
    if (!ctx.HasComponent<Hierarchy>(child)) ctx.AddComponent<Hierarchy>(child);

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