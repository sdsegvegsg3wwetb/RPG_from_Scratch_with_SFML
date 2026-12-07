#pragma once

#include "Context.hpp"
#include <SFML/Graphics.hpp>
#include "TextureRegistry.hpp"
//#include "Events.hpp"
#include "TileConfig.hpp"

class CustomTile
{
public:
    virtual ~CustomTile() = default;

    virtual void init(GameContext& context) {}
    virtual void onInteract(GameContext& context) {}
    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) {}
    virtual void update(GameContext& context) {}
};