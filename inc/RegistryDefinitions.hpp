#pragma once

#define STATIC_TILE_LIST(X) \
    X(Grass) \
    X(Stone) \
    X(EmptyCol)

#define CUSTOM_TILE_LIST(X) \
    X(Water) \
    X(Chest) \
    X(LeftCoastTeleport) \
    X(LeftMeadowTeleport)

#define TEXTURE_LIST(X) \
    X(Grass,            "std/grass.png") \
    X(Stone,             "std/wall.png") \
    X(WaterAnimation,   "animations/water.png") \
    X(Villager,         "std/villager.png") \
    X(PauseUIT,          "overlays/pauseui.png") \
    X(PlayerTexture,     "player/player.png") \
    X(Snowflake,         "overlays/snowflake.png") \
    X(Background,         "backgrounds/std_background.png") \
    X(NineSlice,          "std/NineSlice.png") \
    X(NineSliceButton,     "std/NineSliceButton.png") \
    X(SaveSelectorBackground,   "backgrounds/saveselector.png")

#define FONT_LIST(X) \
    X(Calibri, "calibri.ttf")

#define SCENE_LIST(X) \
    X(StartScene)     \
    X(RoomScene)      \
    X(SaveSelectorScene)

#define ROOM_LIST(X) \
    X(Coast)     \
    X(Meadow)


    

