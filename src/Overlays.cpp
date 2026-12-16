#include "OverlayManager.hpp"

#include <cmath>
#include <stdexcept>

#include "Context.hpp"
#include "RenderSettings.hpp"
#include "ResourceSingletons.hpp"
#include "Debug.h"

// PAUSE UI

PauseUI::PauseUI()
    : overlaytex(TextureManager::getInstance().get(TextureID::PauseUIT)),
      sprite(*overlaytex),
      background(RenderSettings::View)
{
    background.setFillColor(sf::Color(0, 0, 0, 130));

    sprite.setOrigin(sprite.getLocalBounds().size / 2.f);
    sprite.setPosition(RenderSettings::View / 2.f);
}

void PauseUI::draw(RenderContext& context)
{
    context.target.draw(background);
    context.target.draw(sprite);
}


// PARTICLE OVERLAY

ParticleOverlay::ParticleOverlay()
{
    active = false;
    pauseWorld = false;
}

void ParticleOverlay::set(const ParticleData newData)
{
    if (newData.texture == TextureID::None)
        throw std::runtime_error(
            "ParticleOverlay requires a texture");

    if (newData.count <= 0)
        throw std::runtime_error(
            "ParticleOverlay requires particles");

    data = newData;

    texture = TextureManager::getInstance().get(data.texture);

    if (!texture)
        throw std::runtime_error(
            "Particle texture not found");

    texturesize = sf::Vector2f(texture->getSize());

    distX = std::uniform_real_distribution<float>(
        0.f, RenderSettings::View.x);

    distY = std::uniform_real_distribution<float>(
        0.f, RenderSettings::View.y);

    const float total =
        std::abs(data.directional_speed.x) +
        std::abs(data.directional_speed.y);

    chance = std::uniform_real_distribution<float>(0.f, total);

    positions.resize(data.count);

    vertexarray.clear();
    vertexarray.resize(data.count * 6);

    for (auto& pos : positions)
        pos = {distX(gen), distY(gen)};

    updateVertexArray();
}

void ParticleOverlay::update(GameContext&)
{
    if (!texture)
        return;

    for (auto& pos : positions)
    {
        pos += data.directional_speed;

        if (pos.x > RenderSettings::View.x ||
            pos.y > RenderSettings::View.y ||
            pos.x < 0.f ||
            pos.y < 0.f)
        {
            pos = generateSpawn();
        }
    }

    updateVertexArray();
}

void ParticleOverlay::draw(RenderContext& context)
{
    if (!texture)
        return;

    sf::RenderStates states;
    states.texture = texture.get();

    context.target.draw(vertexarray, states);
}


// PARTICLE VERTEX GENERATION

void ParticleOverlay::updateVertexArray()
{
    vertexarray.clear();

    const sf::Color color(255, 255, 255, data.opacity);

    for (const auto& pos : positions)
    {
        const sf::Vector2f topLeft = pos;

        const sf::Vector2f topRight =
            pos + sf::Vector2f(texturesize.x, 0.f);

        const sf::Vector2f bottomLeft =
            pos + sf::Vector2f(0.f, texturesize.y);

        const sf::Vector2f bottomRight =
            pos + texturesize;

        vertexarray.append({
            topLeft, color, {0.f, 0.f}
        });

        vertexarray.append({
            topRight, color, {texturesize.x, 0.f}
        });

        vertexarray.append({
            bottomLeft, color, {0.f, texturesize.y}
        });

        vertexarray.append({
            topRight, color, {texturesize.x, 0.f}
        });

        vertexarray.append({
            bottomRight, color, texturesize
        });

        vertexarray.append({
            bottomLeft, color, {0.f, texturesize.y}
        });
    }
}


// ------------------------------------------------------------
// PARTICLE SPAWNING
// ------------------------------------------------------------

sf::Vector2f ParticleOverlay::generateSpawn()
{
    const auto& dir = data.directional_speed;

    const float total =
        std::abs(dir.x) + std::abs(dir.y);

    if (total == 0.f)
        return {distX(gen), distY(gen)};

    if (chance(gen) < std::abs(dir.x))
    {
        return {
            dir.x > 0.f ? 0.f : RenderSettings::View.x,
            distY(gen)
        };
    }

    return {
        distX(gen),
        dir.y > 0.f ? 0.f : RenderSettings::View.y
    };
}


void NavigatorUI::moveUp()
{
    selectedIndex = (selectedIndex + SIZE - 1) % SIZE;
    updateSelection();
}

void NavigatorUI::moveDown()
{
    selectedIndex = (selectedIndex + 1) % SIZE;
    updateSelection();
}

void NavigatorUI::updateSelection()
{
    for (std::size_t i = 0; i < SIZE; ++i)
    {
        if (i == selectedIndex)
        {
            menuOptions[i].setVisualState(TextField::VisualState::Selected);
        }
        else
        {
            menuOptions[i].setVisualState(TextField::VisualState::Normal);
        }
    }
}

void NavigatorUI::select(GameContext& context)
{
    switch (static_cast<MenuOptions>(selectedIndex))
    {
        case MenuOptions::Return:
            this->setActive(false);
            break;

        case MenuOptions::StartMenu:
            context.events.publish(SceneSwitchRequest{SceneID::StartScene});
            break;

        case MenuOptions::Settings:
            //not implemented yet
            break;

        case MenuOptions::SavesBrowser:
            context.events.publish(SceneSwitchRequest{SceneID::SaveSelectorScene});
            break;

        case MenuOptions::QuitDontSave:
            //quit not implemented yet
            RequestClosing::Request = true;
            break;

        case MenuOptions::QuitAndSave:
            //quit not implemented yet
            context.events.publish(SaveGameRequest{});
            RequestClosing::Request = true;
            break;

        case MenuOptions::Count:
            break;
    }
}


NavigatorUI::NavigatorUI()
    : font("../assets/fonts/calibri.ttf"),
      menuOptions{
            TextField(TextureID::NineSliceButton,font),
            TextField(TextureID::NineSliceButton,font),
            TextField(TextureID::NineSliceButton,font),
            TextField(TextureID::NineSliceButton,font),
            TextField(TextureID::NineSliceButton,font),
            TextField(TextureID::NineSliceButton,font)
    }
{
    pauseWorld = true;
    for (std::size_t i = 0; i < SIZE; ++i)
    {
        auto& it = menuOptions[i];
        it.setAlignment(TextField::AlignmentMode::middle);
        it.setPosition({startX,i*spacing + startY});
        it.setSize({600.f,50.f});
        it.setCharacterSize(20);
        it.setPreset(TextField::Preset::Retro);
        it.setString(menuStrings[i]);
    }

    updateSelection();
}

void NavigatorUI::update(GameContext& context)
{
    if (context.input.wasPressed(InputAction::Event))
    {
        select(context);
    }
    if (context.input.wasPressed(InputAction::Down))
    {
        moveDown();
    }
    if (context.input.wasPressed(InputAction::Up))
    {
        moveUp();
    }
}
void NavigatorUI::draw(RenderContext& context)
{
    for (auto& option : menuOptions)
    {
        option.draw(context.target);
    }
}