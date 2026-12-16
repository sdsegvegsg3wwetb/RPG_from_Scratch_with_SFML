#pragma once
#include "../CustomTile.hpp"

class RoomSwitch : public CustomTile
{
private:
    RoomSwitchRequest request;
public:
    RoomSwitch(RoomSwitchRequest request)
      : request(request)
    {
    }

    void onInteract(GameContext& context) override
    {
        context.events.publish(request);
    }
};