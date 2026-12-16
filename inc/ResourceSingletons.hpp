#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include "ResourceTemplates.hpp"
#include "ResourceIDs.hpp"

//foreward declaration
class StaticTileData;
class CustomTile;
class Room;

// Registry Meyer-Singletons

class TextureManager
{
private:
    ResourceRegistry<TextureID, std::string> pathRegistry;
    ResourceCache<TextureID, sf::Texture> textureCache;

    std::string assetDirectory = "../assets/textures/";

    TextureManager();

    void init();

    std::shared_ptr<sf::Texture> initTexture(TextureID id);

public:
    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    static TextureManager& getInstance()
    {
        static TextureManager instance;
        return instance;
    }

    std::string getPath(TextureID id) const;

    std::shared_ptr<sf::Texture> get(TextureID id);

    void clear(TextureID id);
    void clearCache();
};

class TileFactory
{
private:
    UniqueResourceFactory<StaticTileID, StaticTileData> staticTileFactory;
    UniqueResourceFactory<CustomTileID, CustomTile> customTileFactory;

    TileFactory();

    void init();

public:
    TileFactory(const TileFactory&) = delete;
    TileFactory& operator=(const TileFactory&) = delete;

    static TileFactory& getInstance()
    {
        static TileFactory instance;
        return instance;
    }

    std::unique_ptr<StaticTileData> create(StaticTileID id) const;

    std::unique_ptr<CustomTile> create(CustomTileID id) const;
};

class FontManager
{
private:
    ResourceRegistry<FontID, std::string> pathRegistry;
    ResourceCache<FontID, sf::Font> fontCache;

    std::string assetDirectory = "../assets/fonts/";

    FontManager();

    void init();

    std::shared_ptr<sf::Font> initFont(FontID id);

public:
    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    static FontManager& getInstance()
    {
        static FontManager instance;
        return instance;
    }

    std::string getPath(FontID id) const;

    std::shared_ptr<sf::Font> get(FontID id);

    void clear(FontID id);

    void clearCache();
};

class RoomFactory
{
private:
    UniqueResourceFactory<RoomID, Room> roomFactory;

    RoomFactory();

    void init();

public:
    RoomFactory(const RoomFactory&) = delete;
    RoomFactory& operator=(const RoomFactory&) = delete;

    static RoomFactory& getInstance()
    {
        static RoomFactory instance;
        return instance;
    }

    std::unique_ptr<Room> create(RoomID id) const;
};


namespace to_main
{
    /// @brief First-time initialization of all resource managers.
    void RegistryResources();
}
