#pragma once
#include "Context.hpp"

///A Scene represents a distinct state of the game. It defines the game's
///current presentation and behavior, including its own update and rendering logic.
///The game has exactly one active Scene at any given time, and only one Scene exists
///in memory. When switching to another Scene, the current Scene is destroyed and replaced
///by a newly created one.
///Scenes act as the states of the game's state machine.
///Transitions between them are handled by the SceneManager.
///Data that must persist across scene transitions must be stored outside individual Scenes.

class Scene
{
public:
    GameContext& context;
    RenderContext& rcontext;
    Scene(GameContext& gamecontext, RenderContext& rendercontext)
      : context(gamecontext), rcontext(rendercontext)
    {
        
    }
    virtual ~Scene() = default;
    
    virtual void init() {}
    virtual void update() = 0;
    virtual void draw() = 0;
    virtual void save() {}
};