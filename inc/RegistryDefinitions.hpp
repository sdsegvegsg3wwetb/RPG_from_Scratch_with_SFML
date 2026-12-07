#pragma once

#define STATIC_TILE_LIST \
    X(Grass, GrassData) \
    X(Stone, StoneData) \
    X(EmptyCol, EmptyColData)

#define CUSTOM_TILE_LIST \
    X(Water, WaterTile) \
    X(Chest, ChestTile)

#define STD_PATH "../assets/std/"

#define TEXTURE_LIST \
    X(Grass,            "std/grass.png") \
    X(Stone,             "std/wall.png") \
    X(WaterAnimation,   "animations/water.png") \
    X(Villager,         "std/villager.png") \
    X(PauseUIT,          "overlays/pauseui.png") \
    X(PlayerTexture,     "player/player.png") \
    X(Snowflake,         "overlays/snowflake.png") \
    X(Background,         "backgrounds/std_background.png") \
    X(NineSlice,          "std/NineSlice.png") \
    X(NineSliceButton,     "std/NineSliceButton.png")
