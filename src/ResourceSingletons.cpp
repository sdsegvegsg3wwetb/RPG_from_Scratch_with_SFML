#include <SFML/Graphics.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include "ResourceTemplates.hpp"
#include "RegistryDefinitions.hpp"
#include "CustomTile.hpp"
#include "StaticTile.hpp"
#include "CustomTiles/Tiles.hpp"
#include "StaticTiles/Tiles.hpp"
#include "ResourceIDs.hpp"
#include "ResourceSingletons.hpp"
#include "Debug.h"
#include "Room.hpp"

// Registry Meyer-Singletons

TextureManager::TextureManager()
{
    init();
}

void TextureManager::init()
{
#define REGISTER_TEXTURE_PATH(name, path) \
    pathRegistry.registerResource(TextureID::name, path);

    TEXTURE_LIST(REGISTER_TEXTURE_PATH)

#undef REGISTER_TEXTURE_PATH
}

std::shared_ptr<sf::Texture> TextureManager::initTexture(TextureID id)
{
    auto texture = std::make_shared<sf::Texture>();

    auto path = getPath(id);

    if (!texture->loadFromFile(path))
    {
         throw std::runtime_error(
            "Failed to load texture: " + path
    );
    }

    return texture;
}

std::string TextureManager::getPath(TextureID id) const
{
    return assetDirectory + pathRegistry.get(id);
}

std::shared_ptr<sf::Texture> TextureManager::get(TextureID id)
{
    return textureCache.getOrCreate(id, [this, id]()
    {
        return initTexture(id);
    });
}

void TextureManager::clear(TextureID id)
{
    textureCache.clear(id);
}

void TextureManager::clearCache()
{
    textureCache.clearCache();
}

TileFactory::TileFactory()
{
    init();
}

void TileFactory::init()
{
#define REGISTER_STATIC_TILE(name) \
    staticTileFactory.registerResource( \
        StaticTileID::name, []() -> std::unique_ptr<StaticTileData> \
        { \
            return std::make_unique<StaticTileData>(name()); \
        });

#define REGISTER_CUSTOM_TILE(name) \
    customTileFactory.registerResource( \
        CustomTileID::name, []() -> std::unique_ptr<CustomTile> \
        { \
            return std::make_unique<name>(); \
        });

    STATIC_TILE_LIST(REGISTER_STATIC_TILE)
    CUSTOM_TILE_LIST(REGISTER_CUSTOM_TILE)

#undef REGISTER_STATIC_TILE
#undef REGISTER_CUSTOM_TILE
}

std::unique_ptr<StaticTileData> TileFactory::create(StaticTileID id) const
{
    return staticTileFactory.create(id);
}

std::unique_ptr<CustomTile> TileFactory::create(CustomTileID id) const
{
    return customTileFactory.create(id);
}

FontManager::FontManager()
{
    init();
}

void FontManager::init()
{
    // Stage 1: Register paths
#define REGISTER_FONT_PATH(name, path) \
    pathRegistry.registerResource(FontID::name, path);

    FONT_LIST(REGISTER_FONT_PATH)

#undef REGISTER_FONT_PATH
}

std::shared_ptr<sf::Font> FontManager::initFont(FontID id)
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

std::string FontManager::getPath(FontID id) const
{
    return assetDirectory + pathRegistry.get(id);
}

std::shared_ptr<sf::Font> FontManager::get(FontID id)
{
    return fontCache.getOrCreate(id, [this, id]()
    {
        return initFont(id);
    });
}

void FontManager::clear(FontID id)
{
    fontCache.clear(id);
}

void FontManager::clearCache()
{
    fontCache.clearCache();
}


RoomFactory::RoomFactory()
{
    init();
}

void RoomFactory::init()
{
    #define REGISTER_ROOM(name) \
    roomFactory.registerResource( \
        RoomID::name, []() -> std::unique_ptr<Room> \
        { \
            return std::make_unique<name>(); \
        });

    ROOM_LIST(REGISTER_ROOM)
}

std::unique_ptr<Room> RoomFactory::create(RoomID id) const
{
    return roomFactory.create(id);
}



// Cleanup

#undef TEXTURE_LIST
#undef STATIC_TILE_LIST
#undef CUSTOM_TILE_LIST
#undef FONT_LIST


namespace to_main
{
    /// @brief First-time initialization of all resource managers.
    void RegistryResources()
    {
        TextureManager::getInstance();
        TileFactory::getInstance();
        FontManager::getInstance();
        RoomFactory::getInstance();
    }
}
