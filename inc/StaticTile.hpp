#pragma once
#include <utility>
#include <vector>
#include <stdint.h>
#include "TextureID.hpp"

namespace StaticTileDefaultConstructionValues
{
    constexpr TextureID Texture = TextureID::NoTexture;
    constexpr uint8_t Opacity = 255;
    constexpr int Position = 1;
    constexpr bool Collision = false;
};

struct TileLayer
{
    TextureID texture = StaticTileDefaultConstructionValues::Texture;
    int position = StaticTileDefaultConstructionValues::Position;
    uint8_t opacity = StaticTileDefaultConstructionValues::Opacity;
};

struct RenderData
{
    std::vector<TileLayer> layers = {TileLayer{}};
};

struct RuntimeData
{
    bool collision = StaticTileDefaultConstructionValues::Collision;
    // generic Sound effects, interaction properties, etc.
};

struct StaticTileData
{
    RenderData render;
    RuntimeData runtime;
};