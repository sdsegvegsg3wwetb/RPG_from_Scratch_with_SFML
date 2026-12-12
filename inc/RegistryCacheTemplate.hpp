#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

// --------------------------------------------------
// Resource Cache
// --------------------------------------------------

template<typename ID, typename Resource>
class ResourceCache
{
public:
    using ResourcePtr = std::shared_ptr<Resource>;
    using Constructor = std::function<ResourcePtr()>;

private:
    static constexpr std::size_t COUNT =
        static_cast<std::size_t>(ID::Count);

    using WeakResourcePtr = std::weak_ptr<Resource>;

    std::array<Constructor, COUNT> registry{};
    std::array<WeakResourcePtr, COUNT> cache{};

    ResourceCache(const ResourceCache&) = delete;
    ResourceCache& operator=(const ResourceCache&) = delete;

    static constexpr bool validID(ID id)
    {
        using Underlying = std::underlying_type_t<ID>;

        const auto value = static_cast<Underlying>(id);

        if constexpr (std::is_signed_v<Underlying>)
        {
            if (value < 0)
                return false;
        }

        return static_cast<std::size_t>(value) < COUNT;
    }

    static constexpr std::size_t index(ID id)
    {
        if (!validID(id))
            throw std::out_of_range("Invalid Resource ID");

        return static_cast<std::size_t>(id);
    }

public:
    ResourceCache() = default;

    // --------------------------------------------------
    // Registration
    // --------------------------------------------------

    void registerResource(ID id, Constructor constructor)
    {
        const auto i = index(id);

        if (!constructor)
            throw std::invalid_argument("Invalid resource constructor");

        registry[i] = std::move(constructor);
        cache[i].reset();
    }

    // --------------------------------------------------
    // Resource Access
    // --------------------------------------------------

    ResourcePtr get(ID id)
    {
        const auto i = index(id);

        if (auto resource = cache[i].lock())
            return resource;

        if (!registry[i])
            throw std::runtime_error("Resource not registered");

        auto resource = registry[i]();

        if (!resource)
            throw std::runtime_error(
                "Resource constructor returned nullptr"
            );

        cache[i] = resource;

        return resource;
    }

    // --------------------------------------------------
    // Cache Management
    // --------------------------------------------------

    bool isCached(ID id) const
    {
        return cache[index(id)].use_count() > 0;
    }

    void clearCache()
    {
        for (auto& resource : cache)
            resource.reset();
    }

    void unregisterResource(ID id)
    {
        const auto i = index(id);

        registry[i] = nullptr;
        cache[i].reset();
    }
};


// --------------------------------------------------
// Generic X-Macro Helpers
// --------------------------------------------------

#define RESOURCE_ENUM_ENTRY(name, ...) name,

#define DECLARE_RESOURCE_ENUM(ENUM_NAME, LIST) \
    enum class ENUM_NAME : std::uint16_t       \
    {                                          \
        LIST(RESOURCE_ENUM_ENTRY)              \
        Count                                  \
    };

#define DECLARE_RESOURCE_CACHE(CACHE_NAME, ENUM_NAME, RESOURCE_TYPE) \
    using CACHE_NAME = ResourceCache<ENUM_NAME, RESOURCE_TYPE>;
/*
//example

#include <SFML/Graphics.hpp>

#include <memory>
#include <stdexcept>
#include <string>

// Include your ResourceCache.hpp

// --------------------------------------------------
// Texture List
// --------------------------------------------------

#define TEXTURE_LIST(X) \
    X(Player,     "player.png") \
    X(Tileset,    "tileset.png") \
    X(Background, "background.png")


// --------------------------------------------------
// Texture ID
// --------------------------------------------------

DECLARE_RESOURCE_ENUM(TextureID, TEXTURE_LIST)


// --------------------------------------------------
// Texture Registry
// --------------------------------------------------

class TextureRegistry
{
private:
    ResourceCache<TextureID, std::string> pathCache;
    ResourceCache<TextureID, sf::Texture> textureCache;

    const std::string assetDirectory = "../assets/textures/";

public:
    static TextureRegistry& getInstance()
    {
        static TextureRegistry instance;
        return instance;
    }

private:
    TextureRegistry()
    {
        initTexturePaths();
        initTextures();
    }

    // --------------------------------------------------
    // Path Registration
    // --------------------------------------------------

    void initTexturePaths()
    {
        #define REGISTER_TEXTURE_PATH(name, path) \
            pathCache.registerResource(TextureID::name, [this] { \
                return std::make_shared<std::string>( \
                    assetDirectory + path \
                ); \
            });

        TEXTURE_LIST(REGISTER_TEXTURE_PATH)

        #undef REGISTER_TEXTURE_PATH
    }

    // --------------------------------------------------
    // Texture Registration
    // --------------------------------------------------

    void initTextures()
    {
        #define REGISTER_TEXTURE(name, path) \
            textureCache.registerResource(TextureID::name, [this] { \
                auto texturePath = pathCache.get(TextureID::name); \
                \
                auto texture = std::make_shared<sf::Texture>(); \
                \
                if (!texture->loadFromFile(*texturePath)) \
                    throw std::runtime_error( \
                        "Failed to load texture: " + *texturePath \
                    ); \
                \
                return texture; \
            });

        TEXTURE_LIST(REGISTER_TEXTURE)

        #undef REGISTER_TEXTURE
    }

public:

    // --------------------------------------------------
    // Public Access
    // --------------------------------------------------

    std::shared_ptr<std::string> getPath(TextureID id)
    {
        return pathCache.get(id);
    }

    std::shared_ptr<sf::Texture> getTexture(TextureID id)
    {
        return textureCache.get(id);
    }

    // --------------------------------------------------
    // Cache Management
    // --------------------------------------------------

    void clearTextureCache()
    {
        textureCache.clearCache();
    }

    void clearPathCache()
    {
        pathCache.clearCache();
    }

    void clearAll()
    {
        textureCache.clearCache();
        pathCache.clearCache();
    }
};


// --------------------------------------------------
// Cleanup
// --------------------------------------------------

#undef TEXTURE_LIST
*/