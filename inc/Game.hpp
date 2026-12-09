#pragma once
#include <SFML/Graphics.hpp>
#include "Context.hpp"
#include "Scene.hpp"
#include "iostream"
#include "RegistryInitializer.hpp"
#include "OverlayManager.hpp"
#include <optional>
#include "SceneManager.hpp"

class Game
{
private:

    friend int main(int argc, char* argv[]);
   
    sf::View gameView;
    sf::RenderWindow window;
    sf::RenderStates states;
    sf::View windowView;
    sf::RenderTexture rendertexture;

    OverlayManager overlay;
    SaveSystem saves;
    EventManager events;
    InputManager input;
    SoundPlayer sounds;
    uint8_t gameTick = 0;


    //EventManager::Subscription Subscriptions;

    GameContext gamecontext{gameTick,input,events,overlay,window,saves,sounds};
    RenderContext prerendercontext{rendertexture,states};
    RenderContext postrendercontext{window,states};

    SceneManager scenes;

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
