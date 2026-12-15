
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
    OpenMap,
    Down,
    Up,
    Left,
    Right,
    Save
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

    void reset()
    {
        pressed = false;
        wasDown = false;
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
    InputState down;
    InputState up;
    InputState left;
    InputState right;
    InputState save;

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

        // Movement
        bool upDown =
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);

        bool downDown =
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);

        bool leftDown =
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);

        bool rightDown =
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);

        if (upDown)
            m_inputDirection.y -= 1;

        if (downDown)
            m_inputDirection.y += 1;

        if (leftDown)
            m_inputDirection.x -= 1;

        if (rightDown)
            m_inputDirection.x += 1;

        // Input actions
        event.update(
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)
        );

        escape.update(
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q)
        );

        inventory.update(
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::I)
        );

        pause.update(
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)
        );

        map.update(
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M)
        );

        save.update(
            sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)
        );

        

        up.update(upDown);
        down.update(downDown);
        left.update(leftDown);
        right.update(rightDown);

        leftClick.update(
            sf::Mouse::isButtonPressed(
                sf::Mouse::Button::Left
            )
        );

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

            case InputAction::Down:
                return down.pressed;

            case InputAction::Up:
                return up.pressed;

            case InputAction::Left:
                return left.pressed;

            case InputAction::Right:
                return right.pressed;

            case InputAction::Save:
                return save.pressed;

            default:
                return false;
        }
    }

    bool isDown(InputAction action) const
    {
        switch (action)
        {
            case InputAction::Event:
                return event.wasDown;

            case InputAction::Escape:
                return escape.wasDown;

            case InputAction::OpenInventory:
                return inventory.wasDown;

            case InputAction::Pause:
                return pause.wasDown;

            case InputAction::LeftClick:
                return leftClick.wasDown;

            case InputAction::OpenMap:
                return map.wasDown;

            case InputAction::Down:
                return down.wasDown;

            case InputAction::Up:
                return up.wasDown;

            default:
                return false;
        }
    }
};