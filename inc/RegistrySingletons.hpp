#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include "ResourceTemplates.hpp"

// Testing Definitions Start

struct StaticTile
{
    int data = 0;
};

inline StaticTile Wall()
{
    return StaticTile{.data = 1};
}

inline StaticTile Grass()
{
    return StaticTile{.data = 2};
}

inline StaticTile Static_Water()
{
    return StaticTile{.data = 2};
}

inline StaticTile Shadow()
{
    return StaticTile{.data = 2};
}

inline StaticTile Empty_No_Collision()
{
    return StaticTile{.data = 2};
}

inline StaticTile Empty_Collision()
{
    return StaticTile{.data = 2};
}

class CustomTile
{
public:
    virtual ~CustomTile() = default;
};

class Water : public CustomTile
{

};

class Chest : public CustomTile
{

};

// Testing Definitions End


// Lists

#define TEXTURE_LIST(X) \
    X(Player,     "player.png") \
    X(Tileset,    "tileset.png") \
    X(Background, "background.png")

#define FONT_LIST(X) \
    X(Calibri,      "calibri.ttf") \
    X(LibreSerif,   "libreserif.ttf")

#define STATIC_TILE_LIST(X) \
    X(Wall) \
    X(Grass) \
    X(Static_Water) \
    X(Shadow) \
    X(Empty_No_Collision) \
    X(Empty_Collision)

#define CUSTOM_TILE_LIST(X) \
    X(Water) \
    X(Chest)


// Enums

DECLARE_RESOURCE_ENUM(TextureID, TEXTURE_LIST)
DECLARE_RESOURCE_ENUM(StaticTileID, STATIC_TILE_LIST)
DECLARE_RESOURCE_ENUM(CustomTileID, CUSTOM_TILE_LIST)
DECLARE_RESOURCE_ENUM(FontID, FONT_LIST)


// Registry Meyer-Singletons

class TextureManager
{
private:
    ResourceRegistry<TextureID, std::string> pathRegistry;
    ResourceCache<TextureID, sf::Texture> textureCache;

    std::string assetDirectory = "assets/textures/";

    TextureManager()
    {
        init();
    }

    void init()
    {
#define REGISTER_TEXTURE_PATH(name, path) \
        pathRegistry.registerResource(TextureID::name, path);

        TEXTURE_LIST(REGISTER_TEXTURE_PATH)

#undef REGISTER_TEXTURE_PATH
    }

    std::shared_ptr<sf::Texture> initTexture(TextureID id)
    {
        auto texture = std::make_shared<sf::Texture>();

        if (!texture->loadFromFile(getPath(id)))
        {
            throw std::runtime_error(
                "Failed to load texture: " + getPath(id)
            );
        }

        return texture;
    }

public:
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    static TextureManager& getInstance()
    {
        static TextureManager instance;
        return instance;
    }

    std::string getPath(TextureID id) const
    {
        return assetDirectory + pathRegistry.get(id);
    }

    std::shared_ptr<sf::Texture> get(TextureID id)
    {
        return textureCache.getOrCreate(id, [this, id]()
        {
            return initTexture(id);
        });
    }

    void clear(TextureID id)
    {
        textureCache.clear(id);
    }

    void clearCache()
    {
        textureCache.clearCache();
    }
};

class TileFactory
{
private:
    ResourceFactory<StaticTileID, StaticTile> staticTileFactory;
    ResourceFactory<CustomTileID, CustomTile> customTileFactory;

    TileFactory()
    {
        init();
    }

    void init()
    {
#define REGISTER_STATIC_TILE(name) \
        staticTileFactory.registerResource( \
            StaticTileID::name, []() -> std::shared_ptr<StaticTile> \
            { \
                return std::make_shared<StaticTile>(name()); \
            });

#define REGISTER_CUSTOM_TILE(name) \
        customTileFactory.registerResource( \
            CustomTileID::name, []() -> std::shared_ptr<CustomTile> \
            { \
                return std::make_shared<name>(); \
            });

        STATIC_TILE_LIST(REGISTER_STATIC_TILE)
        CUSTOM_TILE_LIST(REGISTER_CUSTOM_TILE)

#undef REGISTER_STATIC_TILE
#undef REGISTER_CUSTOM_TILE
    }

public:
    TileFactory(const TileFactory&) = delete;
    TileFactory& operator=(const TileFactory&) = delete;

    static TileFactory& getInstance()
    {
        static TileFactory instance;
        return instance;
    }

    std::shared_ptr<StaticTile> create(StaticTileID id) const
    {
        return staticTileFactory.create(id);
    }

    std::shared_ptr<CustomTile> create(CustomTileID id) const
    {
        return customTileFactory.create(id);
    }
};

class FontManager
{
private:
    ResourceRegistry<FontID, std::string> pathRegistry;
    ResourceCache<FontID, sf::Font> fontCache;

    std::string assetDirectory = "assets/fonts/";

    FontManager()
    {
        init();
    }

    void init()
    {
        // Stage 1: Register paths
#define REGISTER_FONT_PATH(name, path) \
        pathRegistry.registerResource(FontID::name, path);

        FONT_LIST(REGISTER_FONT_PATH)

#undef REGISTER_FONT_PATH
    }

    std::shared_ptr<sf::Font> initFont(FontID id)
    {
        auto font = std::make_shared<sf::Font>();

        if (!font->openFromFile(getPath(id)))
        {
            throw std::runtime_error(
                "Failed to load font: " + getPath(id)
            );
        }
        return font;
    }

public:
    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    static FontManager& getInstance()
    {
        static FontManager instance;
        return instance;
    }

    std::string getPath(FontID id) const
    {
        return assetDirectory + pathRegistry.get(id);
    }

    std::shared_ptr<sf::Font> get(FontID id)
    {
        return fontCache.getOrCreate(id, [this, id]()
        {
            return initFont(id);
        });
    }

    void clear(FontID id)
    {
        fontCache.clear(id);
    }

    void clearCache()
    {
        fontCache.clearCache();
    }
};


// Cleanup

#undef TEXTURE_LIST
#undef STATIC_TILE_LIST
#undef CUSTOM_TILE_LIST
#undef FONT_LIST


namespace to_main
{
    /// @brief First-time initialization of all resource managers.
    inline void RegistryResources()
    {
        TextureManager::getInstance();
        TileFactory::getInstance();
        FontManager::getInstance();
    }
}
