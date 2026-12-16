#pragma once
#include "RoomSwitch.hpp"

class LeftCoastTeleport : public RoomSwitch
{
public:
    LeftCoastTeleport()
      : RoomSwitch({RoomID::Coast,{0,5}})
    {

    }
};

class LeftMeadowTeleport : public RoomSwitch
{
public:
    LeftMeadowTeleport()
      : RoomSwitch({RoomID::Meadow,{0,5}})
    {

    }
};