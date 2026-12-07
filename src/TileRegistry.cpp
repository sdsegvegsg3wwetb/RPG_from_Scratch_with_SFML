#include "TileRegistry.hpp"

#include <stdexcept>
#include <string>
#include <utility>

#include "CustomTiles/Tiles.hpp"
#include "StaticTiles/Tiles.hpp"

TileRegistry& TileRegistry::get()
{
    static TileRegistry registry;
    return registry;
}

void TileRegistry::init()
{
    if (!staticFactories.empty() || !customFactories.empty())
    {
        return;
    }

    // Register static tile factories.
    #define X(name, function) \
        staticFactories.push_back([] { return function(); });
        STATIC_TILE_LIST
    #undef X

    // Register custom tile factories.
    #define X(name, type) \
        customFactories.push_back([] { return std::make_unique<type>(); });
        CUSTOM_TILE_LIST
    #undef X
}

StaticTileData TileRegistry::createStatic(StaticTileID id) const
{
    const auto index = static_cast<size_t>(id);

    if (index >= staticFactories.size())
        throw std::out_of_range(
            "Buffer Overflow from StaticTile at " + std::to_string(index)
        );

    return staticFactories[index]();
}

std::unique_ptr<CustomTile> TileRegistry::createCustom(CustomTileID id) const
{
    const auto index = static_cast<size_t>(id);

    if (index >= customFactories.size())
        throw std::out_of_range(
            "Buffer Overflow from CustomTile at " + std::to_string(index)
        );

    return customFactories[index]();
}
