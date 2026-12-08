#pragma once
#include <SFML/Graphics.hpp>
#include "Context.hpp"
#include "Scene.hpp"
#include "iostream"
#include "RegistryInitializer.hpp"
#include "OverlayManager.hpp"
#include <optional>

class Game
{
private:

    friend int main(int argc, char* argv[]);
   
    sf::View gameView;
    sf::RenderWindow window;
    sf::RenderStates states;
    sf::View windowView;
    sf::RenderTexture rendertexture;

    std::unique_ptr<Scene> scene = nullptr;
    //std::optional<SceneID> pendingSceneChange;

    OverlayManager overlay;
    SaveSystem saves;
    EventManager events;
    InputManager input;
    SoundPlayer sound;
    uint8_t gameTick = 0;


    //EventManager::Subscription Subscriptions;

    GameContext gamecontext{gameTick,input,events,overlay,window,saves,sound};
    RenderContext prerendercontext{rendertexture,states};
    RenderContext postrendercontext{window,states};

public:
    Game();
    void init();
    void run();

private:
    void processEvents();
    void update();
    void render();

    void updateViewport();
};
