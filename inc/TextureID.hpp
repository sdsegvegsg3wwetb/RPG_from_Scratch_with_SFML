#pragma once
#include <cstdint>
#include "RegistryDefinitions.hpp"

enum class TextureID : uint16_t
{
#define X(name, path) name,
    TEXTURE_LIST
#undef X
    NoTexture,
    Count
};