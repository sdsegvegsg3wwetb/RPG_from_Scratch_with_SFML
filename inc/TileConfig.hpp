#pragma once

namespace TileConfig
{
    inline constexpr unsigned int TileSize{64}; //customizable according to ruleset, might bug tho :)
    inline constexpr unsigned int AtlasTileSize{64}; //if lowered, loweres memory usage. might couse artifacts

    static_assert(TileSize != 0, "TileSize cannot be 0");
    static_assert(AtlasTileSize != 0, "AtlasTileSize cannot be 0");

    static_assert(TileSize <= 256, "TileSize must not exceed 256");
    static_assert(AtlasTileSize <= 128, "AtlasTileSize must not exceed 128 due to memory constraints");

    static_assert(AtlasTileSize <= TileSize, "AtlasTileSize cannot exceed TileSize");
    static_assert(TileSize % AtlasTileSize == 0, "AtlasTileSize must be a divisor of TileSize");
}