#pragma once

#include "TextureRegistry.hpp"
#include "TileRegistry.hpp"

class RegistryInitializer
{
public:
    static void init()
    {
        TextureRegistry::get().init();
        TileRegistry::get().init();
    }
};