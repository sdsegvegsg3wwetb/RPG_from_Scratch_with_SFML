#pragma once
#include "EventManager.hpp"
#include "InputManager.hpp"
#include <cstdint>
#include <SFML/Graphics.hpp>
#include "SaveSystem.hpp"
#include "SoundPlayer.hpp"

class OverlayManager;

struct GameContext
{
    uint8_t& gameTick; //global 8-bit gametick

    InputManager& input;      //input manager used to call inputs
    EventManager& events;     //event manager using a callback system
    
    OverlayManager& overlay;           //calling frequently used interfaces like notifications dialogs maps etc.

    sf::RenderTarget& target; //target

    SaveSystem& saves;

    SoundPlayer& sound;
};

struct RenderContext
{
    sf::RenderTarget& target;   //rendertarget
    sf::RenderStates states;    //renderstates of game, if you want to use local states give it per function argument
};