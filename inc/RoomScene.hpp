#pragma once
#include "Scene.hpp"
#include "RoomRegistry.hpp"
#include "Room.hpp"
#include "Player.hpp"
#include "RenderSettings.hpp"
#include <algorithm>
#include <iostream>
#include <optional>

class RoomScene : public Scene
{
private:
    std::unique_ptr<Room> room;
    RoomID rid;
    Player player;

    sf::View view;

    std::optional<RoomID> pendingRoomChange;

    std::vector<EventManager::Subscription> subscriptions;

public:
    RoomScene(GameContext& gamecontext, RenderContext& rendercontext)
      : Scene(gamecontext, rendercontext),
        view({0,0},{RenderSettings::View})
    {
        subscriptions.push_back(context.events.subscribe<RoomSwitchRequest>(
            "RoomScene",
            [this](const RoomSwitchRequest& event)
            {
                requestRoomChange(event.id);
                player.setPosition(event.playerpos);
            }
        ));
        OverlayRuleset gameplayRules;
        //OverlayRule{TYPE: OverlayType::Pause, CONSTRUCTED: true, ALLOWED: true}
        gameplayRules.add(OverlayType::Pause, true, true);
        gameplayRules.add(OverlayType::Inventory, false, true);
        gameplayRules.add(OverlayType::Map, false, true);
        gameplayRules.add(OverlayType::Dialog, false, true);
        gameplayRules.add(OverlayType::Particle, true, true);
        gameplayRules.add(OverlayType::Navigator, true, true);
        context.overlay.applyRuleset(gameplayRules);
    }

    void init() override
    {
        rid = static_cast<RoomID>
        (context.saves.getFlag(FlagID::Room));
        room = RoomFactory::getInstance().create(rid);
        room->init(context);
        player.setPosition(
        sf::Vector2i{context.saves.getFlag(FlagID::PlayerX),
            context.saves.getFlag(FlagID::PlayerY)}
        );
        applyRoomZoom();
        updateView();
    }

    void save() override
    {
        auto playerpos = player.getTilePos();
        sf::Vector2<Flag> playerflags = {
        static_cast<Flag>(playerpos.x), static_cast<Flag>(playerpos.y)};
        context.saves.setFlag(FlagID::PlayerX, playerflags.x);
        context.saves.setFlag(FlagID::PlayerY, playerflags.y);
        context.saves.setFlag(FlagID::Room, static_cast<Flag>(rid));
    }

    void update() override
    {
        if (context.overlay.isWorldPaused())
        {
            return;
        }
        executeRoomChange();
        if (context.input.wasPressed(InputAction::Save))
        {
            context.overlay.activate(OverlayType::Navigator);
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

    void requestRoomChange(RoomID id)
    {
        pendingRoomChange.emplace(id);
    }

    void executeRoomChange()
    {
        if (!pendingRoomChange)
        {
            return;
        }
        room->save(context);

        rid = *pendingRoomChange;
        room = RoomFactory::getInstance().create(rid);
        room->init(context);
        applyRoomZoom();
        pendingRoomChange.reset();
    }

    void applyRoomZoom()
    {
        const sf::Vector2f baseSize = RenderSettings::View;

        const float zoom = room->getZoom();

        view.setSize(baseSize * zoom);
    }
};