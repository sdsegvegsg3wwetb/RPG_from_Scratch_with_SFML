#include "Scene.hpp"
#include "StartScene.hpp"
#include "RoomScene.hpp"
#include "Context.hpp"

#include "Debug.h"

#include <memory>
#include <cstdint>
#include <array>
#include <functional>
#include <optional>

#define SCENE_LIST(X) \
    X(StartScene)     \
    X(RoomScene)

enum class SceneID : uint8_t
{
#define X(class_name) class_name,
    SCENE_LIST(X)
#undef X
    Count
};

class SceneManager
{
private:
    using SceneFactory = std::function<std::unique_ptr<Scene>()>;

    std::array<SceneFactory, static_cast<size_t>(SceneID::Count)> factories{};

    std::unique_ptr<Scene> state;
    SceneID currentScene{SceneID::Count};

    GameContext& context;
    RenderContext& rcontex;

    std::optional<SceneID> pending_scenechange;

public:
    SceneManager(GameContext& gamecontext, RenderContext& rendercontext)
        : context(gamecontext), rcontex(rendercontext)
    {
    }

    void init()
    {
#define X(class_name) \
        factories[static_cast<size_t>(SceneID::class_name)] = \
            [this]() -> std::unique_ptr<Scene> { \
                return std::make_unique<class_name>(context, rcontex); \
            };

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

        const auto id = *pending_scenechange;
        const auto idx = index(id);

        Debug::log("Creating scene: ",static_cast<int>(id));

        auto newScene = factories[idx]();
        newScene->init();

        Debug::log("Scene initialized");

        state = std::move(newScene);
        currentScene = id;

        pending_scenechange.reset();
    }

    uint8_t index(SceneID id)
    {
        return static_cast<uint8_t>(id);
    }
};