#pragma once

#include <SFML/Graphics.hpp>
#include "Room.hpp"
#include "TileConfig.hpp"

class Player
{
private:
    sf::Texture texture;
    sf::Sprite sprite;
    sf::Vector2i tile_position{1,1};
    sf::Vector2f position{64.f,64.f};
    sf::Vector2i looking_direction{0,0};
    const sf::Vector2f moveSpeed{8.f,8.f};
    sf::Vector2i interaction_tile{1,1};

public:
    Player();

    void init(GameContext& context);
    void update(GameContext& context, Room& room);
    void draw(RenderContext& context);

    sf::Vector2f getPosCenter() const;
    sf::Vector2f getPos() const;
    const sf::Vector2f& getPosPtr() const;
    sf::Vector2i getTilePos() const;
    const sf::Vector2i& getTilePosPtr() const;


    void setPosition(const sf::Vector2i pos);

private:
    void move(Room& room, sf::Vector2f movement);
    void updateTexture();
};
