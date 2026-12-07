#pragma once

#include <functional>
#include <memory>
#include <vector>

#include "StaticTile.hpp"
#include "CustomTile.hpp"
#include "RegistryDefinitions.hpp"
#include "TileID.hpp"

class TileRegistry
{
private:
    using StaticFactory = std::function<StaticTileData()>;
    using CustomFactory = std::function<std::unique_ptr<CustomTile>()>;

    std::vector<StaticFactory> staticFactories;
    std::vector<CustomFactory> customFactories;

    TileRegistry() = default;

public:
    static TileRegistry& get();

    void init();

    StaticTileData createStatic(StaticTileID id) const;
    StaticTileData createStaticDirect(uint16_t id) const;

    std::unique_ptr<CustomTile> createCustom(CustomTileID id) const;
    std::unique_ptr<CustomTile> createCustomDirect(uint16_t id) const;
};
