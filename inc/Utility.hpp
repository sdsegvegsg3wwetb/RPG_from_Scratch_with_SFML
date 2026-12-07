#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <cstdint>
#include <algorithm>

#include "TextureRegistry.hpp"

class NineSlice
{
private:
    std::shared_ptr<sf::Texture> texture;
    sf::VertexArray vertices{sf::PrimitiveType::Triangles};
    sf::Vector2f position;
    sf::Vector2f size;
    float SliceSize = 32.f;
    float TextureSize = 96.f;

    void updateVertices();

public:
    NineSlice(TextureID id, float sliceSize = 0.f, float textureSize = 0.f);

    void setSize(sf::Vector2f newSize);
    void setPosition(sf::Vector2f newPosition);

    sf::Vector2f getSize() const;
    sf::Vector2f getPosition() const;
    bool contains(sf::Vector2f point) const;

    void draw(
        sf::RenderTarget& target,
        sf::RenderStates states = sf::RenderStates::Default
    ) const;
};

class TextField : public NineSlice
{
public:
    enum class AlignmentMode : uint8_t
    {
        top_left,
        middle
    };

private:
    sf::Text text;
    sf::Vector2f padding{16.f, 16.f};
    std::string originalString;

    AlignmentMode alignment = AlignmentMode::top_left;

    // Typewriter effect
    sf::String wrappedString;
    bool typewriterEnabled = false;
    float characterDelay = 0.04f;
    float typewriterTimer = 0.f;
    std::size_t visibleCharacters = 0;

    static constexpr float FrameTime = 1.f / 60.f;

    void updateTextPosition();
    void wrapText();
    void applyVisibleText();

public:
    TextField(
        TextureID id,
        const sf::Font& font,
        unsigned int characterSize = 20,
        float SliceSize = 0.f,
        float TextureSize = 0.f
    );

    void setAlignment(AlignmentMode mode);
    AlignmentMode getAlignment() const;

    void setString(const std::string& string);
    void setText(const std::string& string);

    void setCharacterSize(unsigned int size);
    void setFillColor(sf::Color color);
    void setPadding(sf::Vector2f newPadding);

    void setSize(sf::Vector2f size);
    void setPosition(sf::Vector2f position);

    // Typewriter controls
    void setTypewriterEnabled(bool enabled);
    bool isTypewriterEnabled() const;

    void setCharacterDelay(float seconds);
    void finishTypewriter();

    // Call once per frame (60 FPS).
    void update();

    void draw(
        sf::RenderTarget& target,
        sf::RenderStates states = sf::RenderStates::Default
    ) const;
};
