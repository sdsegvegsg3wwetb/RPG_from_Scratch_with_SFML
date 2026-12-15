#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <utility>

/// @warning @bug @attention This system is not thread-safe.
/// @todo use std::mutex for thread-safety.

// Resource ID validation
/// @brief Provides validation and index conversion for resource IDs.
/// @tparam ID Enum class. Sequentially numbered, None as second-to-last,
///         Count as final enum, start at 0.
template<typename ID>
struct ResourceIDHelper
{
    static constexpr std::size_t COUNT =
        static_cast<std::size_t>(ID::None);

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

// ResourceFactory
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

// UniqueResourceFactory
template<typename ID, typename Resource>
class UniqueResourceFactory
{
public:
    using ResourcePtr = std::unique_ptr<Resource>;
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

    bool isRegistered(ID id) const
    {
        return static_cast<bool>(
            factory[ResourceIDHelper<ID>::index(id)]
        );
    }

    void unregisterResource(ID id)
    {
        factory[ResourceIDHelper<ID>::index(id)] = nullptr;
    }

    void clear()
    {
        for (auto& constructor : factory)
            constructor = nullptr;
    }
};

// ResourceRegistry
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
        return registry[ResourceIDHelper<ID>::index(id)];
    }

    Resource& get(ID id)
    {
        return registry[ResourceIDHelper<ID>::index(id)];
    }

    void unregisterResource(ID id)
    {
        registry[ResourceIDHelper<ID>::index(id)] = Resource{};
    }

    void clear()
    {
        for (std::size_t i = 0; i < COUNT; ++i)
            registry[i] = Resource{};
    }
};

// ResourceCache
template<typename ID, typename Resource>
class ResourceCache
{
public:
    using ResourcePtr = std::shared_ptr<Resource>;

private:
    static constexpr std::size_t COUNT =
        ResourceIDHelper<ID>::COUNT;

    std::array<std::weak_ptr<Resource>, COUNT> cache{};

public:
    template<typename Constructor>
    ResourcePtr getOrCreate(ID id, Constructor&& constructor)
    {
        const auto i = ResourceIDHelper<ID>::index(id);

        if (auto resource = cache[i].lock())
            return resource;

        ResourcePtr resource = std::forward<Constructor>(constructor)();

        if (!resource)
            throw std::runtime_error("Resource constructor returned nullptr");

        cache[i] = resource;
        return resource;
    }

    ResourcePtr get(ID id) const
    {
        return cache[ResourceIDHelper<ID>::index(id)].lock();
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
};

// Generic X-Macro Helpers

#define RESOURCE_ENUM_ENTRY(name, ...) name,

#define DECLARE_RESOURCE_ENUM(ENUM_NAME, LIST) \
    enum class ENUM_NAME : std::uint16_t       \
    {                                          \
        LIST(RESOURCE_ENUM_ENTRY)              \
        None,                                  \
        Count                                  \
    };
    