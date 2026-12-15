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
        OverlayRuleset gameplayRules;
        //OverlayRule{TYPE: OverlayType::Pause, CONSTRUCTED: true, ALLOWED: true}
        gameplayRules.add(OverlayType::Pause, true, true);
        gameplayRules.add(OverlayType::Inventory, false, true);
        gameplayRules.add(OverlayType::Map, false, true);
        gameplayRules.add(OverlayType::Dialog, false, true);
        gameplayRules.add(OverlayType::Particle, true, true);
        context.overlay.applyRuleset(gameplayRules);
    }

    void init() override
    {
        room = std::make_unique<Forest>();
        room->init(context);
        player.setPosition(
        sf::Vector2i{context.saves.getFlag(FlagID::PlayerX),
            context.saves.getFlag(FlagID::PlayerY)}
        );
        updateView();
    }

    void save() override
    {
        auto playerpos = player.getTilePos();
        sf::Vector2<Flag> playerflags = {
        static_cast<Flag>(playerpos.x), static_cast<Flag>(playerpos.y)};
        context.saves.setFlag(FlagID::PlayerX, playerflags.x);
        context.saves.setFlag(FlagID::PlayerY, playerflags.y);
    }

    void update() override
    {
        if (context.input.wasPressed(InputAction::Save))
        {
            context.events.publish(SceneSwitchRequest{SceneID::SaveSelectorScene});
        }
        player.update(context,*room);
        room->update(context);

        updateView();
    }
    
    void draw() override
    {
        rcontext.target.setView(view);

        room->drawbeforeobjects(rcontext);
        player.draw(rcontext);
        room->drawafterobjects(rcontext);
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