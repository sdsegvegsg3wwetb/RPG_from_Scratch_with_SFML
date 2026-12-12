#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <utility>

// ==================================================
// Resource ID validation
// ==================================================

template<typename ID>
struct ResourceIDHelper
{
    static constexpr std::size_t COUNT =
        static_cast<std::size_t>(ID::Count);

    static constexpr bool valid(ID id)
    {
        using Underlying = std::underlying_type_t<ID>;
        const auto value = static_cast<Underlying>(id);

        if constexpr (std::is_signed_v<Underlying>)
            if (value < 0)
                return false;

        return static_cast<std::size_t>(value) < COUNT;
    }

    static constexpr std::size_t index(ID id)
    {
        if (!valid(id))
            throw std::out_of_range("Invalid Resource ID");

        return static_cast<std::size_t>(id);
    }
};


// ==================================================
// ResourceFactory
// Stores construction callbacks
// ==================================================

template<typename ID, typename Resource>
class ResourceFactory
{
public:
    using ResourcePtr = std::shared_ptr<Resource>;
    using Constructor = std::function<ResourcePtr()>;

private:
    static constexpr std::size_t COUNT =
        ResourceIDHelper<ID>::COUNT;

    std::array<Constructor, COUNT> factory{};

public:
    void registerResource(ID id, Constructor constructor)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        if (!constructor)
            throw std::invalid_argument("Invalid constructor");

        factory[i] = std::move(constructor);
    }

    ResourcePtr create(ID id) const
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        if (!factory[i])
            throw std::runtime_error("Resource not registered");

        auto resource = factory[i]();

        if (!resource)
            throw std::runtime_error(
                "Resource constructor returned nullptr"
            );

        return resource;
    }

    void unregisterResource(ID id)
    {
        factory[ResourceIDHelper<ID>::index(id)] = nullptr;
    }
};


// ==================================================
// ResourceRegistry
// Stores actual resource data
// ==================================================

template<typename ID, typename Resource>
class ResourceRegistry
{
private:
    static constexpr std::size_t COUNT =
        ResourceIDHelper<ID>::COUNT;

    std::array<Resource, COUNT> registry{};

public:
    void registerResource(ID id, Resource resource)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        registry[i] = std::move(resource);
    }

    const Resource& get(ID id) const
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        return registry[i];
    }

    Resource& get(ID id)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        return registry[i];
    }

    void unregisterResource(ID id)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        registry[i] = Resource{};
    }

    void clear()
    {
        for (std::size_t i = 0; i < COUNT; ++i)
        {
            registry[i] = Resource{};
        }
    }
};


// ==================================================
// ResourceCache
// Returns shared_ptrs and stores weak_ptrs
// ==================================================

template<typename ID, typename Resource>
class ResourceCache
{
public:
    using ResourcePtr = std::shared_ptr<Resource>;
    using Constructor = typename ResourceFactory<ID, Resource>::Constructor;

private:
    static constexpr std::size_t COUNT =
        ResourceIDHelper<ID>::COUNT;

    ResourceFactory<ID, Resource> factory;
    std::array<std::weak_ptr<Resource>, COUNT> cache{};

public:
    void registerResource(ID id, Constructor constructor)
    {
        factory.registerResource(id, std::move(constructor));
    }

    ResourcePtr get(ID id)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        if (auto resource = cache[i].lock())
            return resource;

        auto resource = factory.create(id);
        cache[i] = resource;

        return resource;
    }

    bool isCached(ID id) const
    {
        return !cache[ResourceIDHelper<ID>::index(id)].expired();
    }

    void clear(ID id)
    {
        cache[ResourceIDHelper<ID>::index(id)].reset();
    }

    void clearCache()
    {
        for (auto& resource : cache)
            resource.reset();
    }

    void unregisterResource(ID id)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        cache[i].reset();
        factory.unregisterResource(id);
    }
};


// Generic X-Macro Helpers

#define RESOURCE_ENUM_ENTRY(name, ...) name,

#define DECLARE_RESOURCE_ENUM(ENUM_NAME, LIST) \
    enum class ENUM_NAME : std::uint16_t       \
    {                                          \
        LIST(RESOURCE_ENUM_ENTRY)              \
        Count                                  \
    };

#define DECLARE_RESOURCE_CACHE(CACHE_NAME, ENUM_NAME, RESOURCE_TYPE) \
    using CACHE_NAME = ResourceCache<ENUM_NAME, RESOURCE_TYPE>;
