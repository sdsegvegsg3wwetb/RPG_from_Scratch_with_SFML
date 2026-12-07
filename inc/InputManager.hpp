#pragma once
#include <SFML/Graphics.hpp>
#include "Debug.h"

enum class InputAction
{
    Event,
    Escape,
    OpenInventory,
    Pause,
    LeftClick,
    OpenMap
};

struct InputState
{
    bool pressed = false;
    bool wasDown = false;

    void update(bool isDown)
    {
        pressed = isDown && !wasDown;
        wasDown = isDown;
    }
};

class InputManager
{
private:
    sf::RenderWindow& window;
    const sf::View& view;

    sf::Vector2i m_inputDirection{0, 0};
    sf::Vector2f mousePosition{0.f, 0.f};

    InputState event;
    InputState escape;
    InputState inventory;
    InputState pause;
    InputState leftClick;
    InputState map;

public:
    InputManager(
        sf::RenderWindow& arg_window,
        const sf::View& arg_view
    )
        : window(arg_window),
          view(arg_view)
    {
    }

    void update()
    {
        m_inputDirection = {0, 0};

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
            m_inputDirection.y -= 1;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
            m_inputDirection.y += 1;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            m_inputDirection.x -= 1;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            m_inputDirection.x += 1;

        bool eventDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
        event.update(eventDown);

        bool escapeDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q);
        escape.update(escapeDown);

        bool inventoryDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::I);
        inventory.update(inventoryDown);

        bool pauseDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
        pause.update(pauseDown);

        bool mapDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M);
        map.update(mapDown);

        // Left mouse button
        bool leftClickDown =
            sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);

        leftClick.update(leftClickDown);

        // Mouse position in view coordinates
        mousePosition = window.mapPixelToCoords(
            sf::Mouse::getPosition(window),
            view
        );
    }

    sf::Vector2i inputDirection() const
    {
        return m_inputDirection;
    }

    sf::Vector2f getMousePos() const
    {
        return mousePosition;
    }

    bool wasPressed(InputAction action) const
    {
        switch (action)
        {
            case InputAction::Event:
                return event.pressed;

            case InputAction::Escape:
                return escape.pressed;

            case InputAction::OpenInventory:
                return inventory.pressed;

            case InputAction::Pause:
                return pause.pressed;

            case InputAction::LeftClick:
                return leftClick.pressed;

            case InputAction::OpenMap:
                return map.pressed;

            default:
                return false;
        }
    }
};