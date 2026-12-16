#pragma once

#include "Scene.hpp"
#include "StartScene.hpp"
#include "RoomScene.hpp"
#include "SaveSelectorScene.hpp"
#include "Context.hpp"

#include "Debug.h"

#include <memory>
#include <cstdint>
#include <array>
#include <functional>
#include <optional>
#include <vector>
#include <iostream>

#include "RegistryDefinitions.hpp"
#include "ResourceTemplates.hpp"
#include "ResourceIDs.hpp"

class SceneManager
{
private:
    UniqueResourceFactory<SceneID, Scene> factories;

    std::unique_ptr<Scene> state;
    SceneID currentScene{SceneID::None};

    GameContext& context;
    RenderContext& rcontext;

    std::optional<SceneID> pending_scenechange;

    std::vector<EventManager::Subscription> subscriptions;

public:
    SceneManager(GameContext& gamecontext, RenderContext& rendercontext)
        : context(gamecontext), rcontext(rendercontext)
    {
        subscriptions.push_back(context.events.subscribe<SceneSwitchRequest>(
            "SceneManager",
            [this](const SceneSwitchRequest& event)
            {
                requestSceneChange(event.id);
            }
        ));
        subscriptions.push_back(context.events.subscribe<SaveGameRequest>(
            "SceneManager",
            [this](const SaveGameRequest&)
            {
                if (state)
                    state->save();

                context.saves.saveCurrentSave();
            }
        ));
    }

    void init()
    {
#define X(class_name) \
        factories.registerResource(SceneID::class_name, \
            [this]() -> std::unique_ptr<Scene> { \
                return std::make_unique<class_name>(context, rcontext); \
            });

        SCENE_LIST(X)

#undef X
    }

    void update()
    {
        executeSceneChange();

        if (!state)
            return;

        state->update();
    }

    void draw()
    {
        if (!state)
            return;

        state->draw();
    }

    void requestSceneChange(SceneID id)
    {
        if (pending_scenechange)
            std::cerr << "Warning: Overwriting pending scene change\n";

        pending_scenechange.emplace(id);
    }

    void executeSceneChange()
    {
        if (!pending_scenechange)
            return;

        rcontext.target.setView(sf::View{sf::FloatRect{{0.f,0.f},{RenderSettings::View}}});
        
        OverlayRuleset gameplayRules;
        //OverlayRule{TYPE: OverlayType::Pause, CONSTRUCTED: true, ALLOWED: true}
        gameplayRules.add(OverlayType::Pause, true, true);
        gameplayRules.add(OverlayType::Inventory, false, false);
        gameplayRules.add(OverlayType::Map, false, false);
        gameplayRules.add(OverlayType::Dialog, false, false);
        gameplayRules.add(OverlayType::Particle, false, false);
        gameplayRules.add(OverlayType::Navigator, false, false);
        context.overlay.applyRuleset(gameplayRules);

        const auto id = *pending_scenechange;

        if (id == SceneID::None)
        {
            state.reset();
            currentScene = SceneID::None;
            pending_scenechange.reset();
            return;
        }

        Debug::log("Creating scene: ", static_cast<int>(id));

        auto newScene = factories.create(id);
        newScene->init();

        Debug::log("Scene initialized");
        if (state)
        {
            state->save();
        }

        state = std::move(newScene);
        currentScene = id;

        pending_scenechange.reset();
    }

    uint8_t index(SceneID id)
    {
        return static_cast<uint8_t>(id);
    }

    SceneID getCurrentScene() const
    {
        return currentScene;
    }

    Scene* getCurrentScenePtr() const
    {
        return state.get();
    }
};
