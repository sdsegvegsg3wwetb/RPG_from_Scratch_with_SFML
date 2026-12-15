#pragma once

#include "../StaticTile.hpp"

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


inline StaticTileData EmptyCol()
{
    return StaticTileData{
        {},{RuntimeData{true}}
    };
}

inline StaticTileData Grass()
{
    return MAKE_SIMPLE_TILE(TextureID::Grass);
}

inline StaticTileData Stone()
{
    return MAKE_SIMPLE_COL_TILE(TextureID::Stone);
}