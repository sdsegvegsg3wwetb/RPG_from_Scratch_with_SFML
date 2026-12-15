#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cstddef>

#include "ResourceSingletons.hpp"

// NineSlice
class NineSlice
{
private:
    std::shared_ptr<sf::Texture> texture;
    sf::VertexArray vertices{sf::PrimitiveType::Triangles};

    sf::Vector2f position;
    sf::Vector2f size;

    sf::Color tint = sf::Color::White;

    float SliceSize = 32.f;
    float TextureSize = 96.f;

    void updateVertices();

public:
    NineSlice(TextureID id, float sliceSize = 0.f, float textureSize = 0.f);

    void setSize(sf::Vector2f newSize);
    void setPosition(sf::Vector2f newPosition);
    void setColor(sf::Color color);

    sf::Vector2f getSize() const;
    sf::Vector2f getPosition() const;

    bool contains(sf::Vector2f point) const;

    void draw(
        sf::RenderTarget& target,
        sf::RenderStates states = sf::RenderStates::Default
    ) const;
};


// TextField

class TextField : public NineSlice
{
public:
    enum class AlignmentMode : uint8_t
    {
        top_left,
        middle
    };

    enum class VisualState : uint8_t
    {
        Normal,
        Selected,
        Disabled
    };

    struct Style
    {
        sf::Color normalText = sf::Color::White;
        sf::Color selectedText = sf::Color::Yellow;
        sf::Color disabledText = sf::Color(120, 120, 120);

        sf::Color normalTint = sf::Color::White;
        sf::Color selectedTint = sf::Color(255, 220, 100);
        sf::Color disabledTint = sf::Color(100, 100, 100);
    };

private:
    sf::Text text;

    sf::Vector2f padding{16.f, 16.f};
    std::string originalString;

    AlignmentMode alignment = AlignmentMode::top_left;

    Style style;
    VisualState visualState = VisualState::Normal;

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
    void applyVisualState();

public:
    TextField(
        TextureID id,
        const sf::Font& font,
        unsigned int characterSize = 20,
        float SliceSize = 0.f,
        float TextureSize = 0.f
    );

    // Layout
    void setAlignment(AlignmentMode mode);
    AlignmentMode getAlignment() const;

    void setString(const std::string& string);
    void setText(const std::string& string);

    void setCharacterSize(unsigned int size);
    void setFillColor(sf::Color color);
    void setPadding(sf::Vector2f newPadding);

    void setSize(sf::Vector2f size);
    void setPosition(sf::Vector2f position);

    // Visual states
    void setVisualState(VisualState state);
    VisualState getVisualState() const;

    void setStyle(const Style& newStyle);
    const Style& getStyle() const;

    // Typewriter controls
    void setTypewriterEnabled(bool enabled);
    bool isTypewriterEnabled() const;

    void setCharacterDelay(float seconds);
    void finishTypewriter();

    void update();

    enum class Preset
    {
        Default,
        Retro,
        Selected,
        Disabled,
        Danger,
        Success
    };

    void setPreset(Preset preset);

    void draw(
        sf::RenderTarget& target,
        sf::RenderStates states = sf::RenderStates::Default
    ) const;
};


// Scroller
class Scroller
{
private:
    sf::Vector2f position{0.f, 0.f};
    sf::Vector2f elementSize{100.f, 50.f};

    float spacing = 10.f;

    std::size_t visibleElements = 6;
    std::size_t firstVisible = 0;

    void update(std::size_t selected, std::size_t elementCount)
    {
        if (elementCount == 0)
        {
            firstVisible = 0;
            return;
        }

        selected = std::min(selected, elementCount - 1);

        if (selected < firstVisible)
        {
            firstVisible = selected;
        }
        else if (selected - firstVisible >= visibleElements)
        {
            firstVisible = selected - visibleElements + 1;
        }

        const std::size_t maxFirstVisible =
            elementCount > visibleElements
                ? elementCount - visibleElements
                : 0;

        firstVisible = std::min(firstVisible, maxFirstVisible);
    }

public:

    void setPosition(sf::Vector2f newPosition)
    {
        position = newPosition;
    }

    void setElementSize(sf::Vector2f newSize)
    {
        elementSize = newSize;
    }

    void setSpacing(float newSpacing)
    {
        spacing = std::max(0.f, newSpacing);
    }

    void setVisibleElements(std::size_t count)
    {
        visibleElements = std::max<std::size_t>(1, count);
    }

    sf::Vector2f getPosition() const
    {
        return position;
    }

    std::size_t getFirstVisible() const
    {
        return firstVisible;
    }

    std::size_t getVisibleElements() const
    {
        return visibleElements;
    }

    // Draw and arrange visible elements.

    template<typename T>
    void draw(
        sf::RenderTarget& target,
        std::vector<T>& elements,
        std::size_t selected,
        sf::RenderStates states = sf::RenderStates::Default
    )
    {
        update(selected, elements.size());

        const float step = elementSize.y + spacing;

        const std::size_t end = std::min(
            firstVisible + visibleElements,
            elements.size()
        );

        for (std::size_t i = firstVisible; i < end; ++i)
        {
            elements[i].setPosition({
                position.x,
                position.y + static_cast<float>(i - firstVisible) * step
            });

            elements[i].draw(target, states);
        }
    }

    void reset()
    {
        firstVisible = 0;
    }
};