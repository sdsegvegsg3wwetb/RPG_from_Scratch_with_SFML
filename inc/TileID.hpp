#pragma once
#include <cstdint>
#include "RegistryDefinitions.hpp"

enum class StaticTileID : uint16_t
{
#define X(name, function) name,
    STATIC_TILE_LIST
#undef X
};

enum class CustomTileID : uint16_t
{
#define X(name, type) name,
    CUSTOM_TILE_LIST
#undef X
    None
};