#pragma once
#include "CustomTile.hpp"
#include "../TextureRegistry.hpp"
#include "../TextureID.hpp"
#include <memory>
#include <stdexcept>

class FourCycleAnimation : public CustomTile
{
private:
    sf::Sprite sprite;

    uint8_t currentFrame = 0;

protected:
    explicit FourCycleAnimation(TextureID textureID)
        : sprite(*TextureRegistry::get().getTexture(textureID))
    {
        sprite.setTextureRect(sf::IntRect({0, 0}, {64, 64}));
    }

public:
    void draw(sf::RenderTarget& target, sf::RenderStates states) override
    {
        target.draw(sprite, states);
    }

    void update(GameContext& context) override
    {
        if (context.gameTick % 16 != 0)
            return;

        currentFrame = (currentFrame + 1) % 4;

        sprite.setTextureRect(
            sf::IntRect(
                {static_cast<int>(currentFrame) * 64, 0},
                {64, 64}
            )
        );
    }
};