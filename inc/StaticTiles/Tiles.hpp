#pragma once

#include "../StaticTile.hpp"
#include "../TextureID.hpp"

#define MAKE_SIMPLE_TILE(texture_id) \
    StaticTileData{                  \
        RenderData{                  \
            std::vector<TileLayer>{  \
                TileLayer{           \
                    texture_id,      \
                    1,               \
                    255              \
                }                    \
            }                        \
        },                           \
        RuntimeData{}                \
    }

#define MAKE_SIMPLE_COL_TILE(texture_id) \
    StaticTileData{                  \
        RenderData{                  \
            std::vector<TileLayer>{  \
                TileLayer{           \
                    texture_id,      \
                    1,               \
                    255              \
                }                    \
            }                        \
        },                           \
        RuntimeData{true}                \
    }


inline StaticTileData EmptyColData()
{
    return StaticTileData{
        {},{RuntimeData{true}}
    };
}

inline StaticTileData GrassData()
{
    return MAKE_SIMPLE_TILE(TextureID::Grass);
}

inline StaticTileData StoneData()
{
    return MAKE_SIMPLE_COL_TILE(TextureID::Stone);
}