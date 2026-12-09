#pragma once
#include "Scene.hpp"
#include "RoomRegistry.hpp"
#include "Room.hpp"
#include "Player.hpp"
#include "RenderSettings.hpp"
#include <algorithm>
#include <iostream>

class RoomScene : public Scene
{
private:
    std::unique_ptr<Room> room;
    Player player;

    sf::View view;

public:
    RoomScene(GameContext& gamecontext, RenderContext& rendercontext)
      : Scene(gamecontext, rendercontext),
        view({0,0},{RenderSettings::View})
    {
    }

    void init() override
    {
    }

    void update() override
    {
        player.update(context,*room);
        room->update(context);

        updateView();
    }
    
    void draw() override
    {
        context.target.setView(view);

        room->drawbeforeobjects(rcontext);
        player.draw(rcontext);
        room->drawafterobjects(rcontext);
    }

    void save() override
    {

    }

private:
    void updateView()
    {
        const sf::IntRect tileBounds = room->getCameraBounds();

        const sf::FloatRect bounds{
            sf::Vector2f(tileBounds.position) * static_cast<float>(TileConfig::TileSize),
            sf::Vector2f(tileBounds.size) * static_cast<float>(TileConfig::TileSize)
        };

        const sf::Vector2f playerPos = player.getPos();
        const sf::Vector2f halfView = view.getSize() / 2.f;

        sf::Vector2f center = playerPos;

        center.x = bounds.size.x <= view.getSize().x
            ? bounds.position.x + bounds.size.x / 2.f
            : std::clamp(
                center.x,
                bounds.position.x + halfView.x,
                bounds.position.x + bounds.size.x - halfView.x
            );

        center.y = bounds.size.y <= view.getSize().y
            ? bounds.position.y + bounds.size.y / 2.f
            : std::clamp(
                center.y,
                bounds.position.y + halfView.y,
                bounds.position.y + bounds.size.y - halfView.y
            );

        view.setCenter(center);
    }
};