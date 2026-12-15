#include "Utility.hpp"

#include <algorithm>

// NineSlice
void NineSlice::updateVertices()
{
    const float borderX = std::min(SliceSize, size.x * 0.5f);
    const float borderY = std::min(SliceSize, size.y * 0.5f);

    float x[4] = {
        0.f,
        borderX,
        size.x - borderX,
        size.x
    };

    float y[4] = {
        0.f,
        borderY,
        size.y - borderY,
        size.y
    };

    float u[4] = {
        0.f,
        SliceSize,
        TextureSize - SliceSize,
        TextureSize
    };

    float v[4] = {
        0.f,
        SliceSize,
        TextureSize - SliceSize,
        TextureSize
    };

    std::size_t index = 0;

    for (int row = 0; row < 3; ++row)
    {
        for (int col = 0; col < 3; ++col)
        {
            sf::Vector2f positions[] = {
                {x[col],     y[row]},
                {x[col + 1], y[row]},
                {x[col + 1], y[row + 1]},

                {x[col],     y[row]},
                {x[col + 1], y[row + 1]},
                {x[col],     y[row + 1]}
            };

            sf::Vector2f texCoords[] = {
                {u[col],     v[row]},
                {u[col + 1], v[row]},
                {u[col + 1], v[row + 1]},

                {u[col],     v[row]},
                {u[col + 1], v[row + 1]},
                {u[col],     v[row + 1]}
            };

            for (int i = 0; i < 6; ++i)
            {
                vertices[index].position = positions[i] + position;
                vertices[index].texCoords = texCoords[i];

                ++index;
            }
        }
    }
}

NineSlice::NineSlice(
    TextureID id,
    float sliceSize,
    float textureSize
)
    : texture(TextureManager::getInstance().get(id)),
      SliceSize(
          sliceSize > 0.f
              ? sliceSize
              : (textureSize > 0.f
                    ? textureSize
                    : static_cast<float>(texture->getSize().x)) / 3.f
      ),
      TextureSize(
          textureSize > 0.f
              ? textureSize
              : static_cast<float>(texture->getSize().x)
      )
{
    vertices.resize(9 * 6);
}

void NineSlice::setSize(sf::Vector2f newSize)
{
    size = newSize;
    updateVertices();
}

void NineSlice::setPosition(sf::Vector2f newPosition)
{
    position = newPosition;
    updateVertices();
}

void NineSlice::setColor(sf::Color color)
{
    tint = color;

    for (std::size_t i = 0; i < vertices.getVertexCount(); ++i)
        vertices[i].color = tint;
}

sf::Vector2f NineSlice::getSize() const
{
    return size;
}

sf::Vector2f NineSlice::getPosition() const
{
    return position;
}

bool NineSlice::contains(sf::Vector2f point) const
{
    return point.x >= position.x &&
           point.y >= position.y &&
           point.x <= position.x + size.x &&
           point.y <= position.y + size.y;
}

void NineSlice::draw(
    sf::RenderTarget& target,
    sf::RenderStates states
) const
{
    states.texture = texture.get();
    target.draw(vertices, states);
}

// TextField
TextField::TextField(
    TextureID id,
    const sf::Font& font,
    unsigned int characterSize,
    float SliceSize,
    float TextureSize
)
    : NineSlice(id, SliceSize, TextureSize),
      text(font)
{
    text.setCharacterSize(characterSize);
    applyVisualState();
}

void TextField::updateTextPosition()
{
    auto bounds = text.getLocalBounds();
    auto size = getSize();
    auto position = getPosition();

    text.setOrigin(bounds.position);

    sf::Vector2f textPosition;

    switch (alignment)
    {
        case AlignmentMode::top_left:
        {
            textPosition = {
                position.x + padding.x,
                position.y + padding.y
            };
            break;
        }

        case AlignmentMode::middle:
        {
            const float contentWidth =
                size.x - padding.x * 2.f;

            const float contentHeight =
                size.y - padding.y * 2.f;

            textPosition = {
                position.x + padding.x +
                    (contentWidth - bounds.size.x) / 2.f,

                position.y + padding.y +
                    (contentHeight - bounds.size.y) / 2.f
            };
            break;
        }
    }

    text.setPosition(textPosition);
}

void TextField::wrapText()
{
    std::string wrapped;
    std::string currentLine;
    std::string word;

    const float maxWidth = getSize().x - padding.x * 2.f;

    for (std::size_t i = 0; i <= originalString.size(); ++i)
    {
        char character = (i < originalString.size())
            ? originalString[i]
            : ' ';

        if (character == ' ' || character == '\n')
        {
            if (!word.empty())
            {
                std::string candidate = currentLine;

                if (!candidate.empty())
                    candidate += ' ';

                candidate += word;

                text.setString(candidate);

                float width = text.getLocalBounds().size.x;

                if (width > maxWidth && !currentLine.empty())
                {
                    wrapped += currentLine + '\n';
                    currentLine = word;
                }
                else
                {
                    currentLine = candidate;
                }

                word.clear();
            }

            if (character == '\n')
            {
                wrapped += currentLine + '\n';
                currentLine.clear();
            }
        }
        else
        {
            word += character;
        }
    }

    wrapped += currentLine;

    wrappedString = sf::String(wrapped);

    visibleCharacters = std::min(
        visibleCharacters,
        wrappedString.getSize()
    );

    if (!typewriterEnabled)
        visibleCharacters = wrappedString.getSize();

    applyVisibleText();
}

void TextField::applyVisibleText()
{
    const std::size_t count = std::min(
        visibleCharacters,
        wrappedString.getSize()
    );

    text.setString(wrappedString.substring(0, count));

    updateTextPosition();
}



// Layout
void TextField::setAlignment(AlignmentMode mode)
{
    alignment = mode;
    updateTextPosition();
}

TextField::AlignmentMode TextField::getAlignment() const
{
    return alignment;
}

void TextField::setString(const std::string& string)
{
    originalString = string;

    visibleCharacters = 0;
    typewriterTimer = 0.f;

    wrapText();
}

void TextField::setText(const std::string& string)
{
    setString(string);
}

void TextField::setCharacterSize(unsigned int size)
{
    text.setCharacterSize(size);
    wrapText();
}

void TextField::setFillColor(sf::Color color)
{
    text.setFillColor(color);
}

void TextField::setPadding(sf::Vector2f newPadding)
{
    padding = newPadding;
    wrapText();
}

void TextField::setSize(sf::Vector2f size)
{
    NineSlice::setSize(size);
    wrapText();
}

void TextField::setPosition(sf::Vector2f position)
{
    NineSlice::setPosition(position);
    updateTextPosition();
}

// Visual states
void TextField::setVisualState(VisualState state)
{
    if (visualState == state)
        return;

    visualState = state;
    applyVisualState();
}

TextField::VisualState TextField::getVisualState() const
{
    return visualState;
}

void TextField::setStyle(const Style& newStyle)
{
    style = newStyle;
    applyVisualState();
}

const TextField::Style& TextField::getStyle() const
{
    return style;
}

void TextField::applyVisualState()
{
    switch (visualState)
    {
        case VisualState::Normal:
        {
            text.setFillColor(style.normalText);
            setColor(style.normalTint);
            break;
        }

        case VisualState::Selected:
        {
            text.setFillColor(style.selectedText);
            setColor(style.selectedTint);
            break;
        }

        case VisualState::Disabled:
        {
            text.setFillColor(style.disabledText);
            setColor(style.disabledTint);
            break;
        }
    }
}


// Typewriter effect
void TextField::setTypewriterEnabled(bool enabled)
{
    typewriterEnabled = enabled;

    typewriterTimer = 0.f;

    if (enabled)
        visibleCharacters = 0;
    else
        visibleCharacters = wrappedString.getSize();

    applyVisibleText();
}

bool TextField::isTypewriterEnabled() const
{
    return typewriterEnabled;
}

void TextField::setCharacterDelay(float seconds)
{
    characterDelay = std::max(0.001f, seconds);
}

void TextField::finishTypewriter()
{
    visibleCharacters = wrappedString.getSize();
    typewriterTimer = 0.f;

    applyVisibleText();
}

void TextField::update()
{
    if (!typewriterEnabled)
        return;

    if (visibleCharacters >= wrappedString.getSize())
        return;

    typewriterTimer += FrameTime;

    while (
        typewriterTimer >= characterDelay &&
        visibleCharacters < wrappedString.getSize()
    )
    {
        typewriterTimer -= characterDelay;
        ++visibleCharacters;
    }

    applyVisibleText();
}


    void TextField::setPreset(Preset preset)
    {
        Style newStyle;

        switch (preset)
        {
        case Preset::Default:
            newStyle.normalText = sf::Color::White;
            newStyle.selectedText = sf::Color::Yellow;
            newStyle.disabledText = sf::Color(120, 120, 120);

            newStyle.normalTint = sf::Color::White;
            newStyle.selectedTint = sf::Color(255, 255, 255);
            newStyle.disabledTint = sf::Color(100, 100, 100);
            break;

        case Preset::Retro:
            newStyle.normalText = sf::Color(230, 220, 180);
            newStyle.selectedText = sf::Color(255, 210, 80);
            newStyle.disabledText = sf::Color(100, 95, 80);

            newStyle.normalTint = sf::Color(180, 160, 110);
            newStyle.selectedTint = sf::Color(255, 220, 120);
            newStyle.disabledTint = sf::Color(100, 100, 100);
            break;

        case Preset::Selected:
            newStyle.normalText = sf::Color::White;
            newStyle.selectedText = sf::Color::Yellow;
            newStyle.disabledText = sf::Color(120, 120, 120);

            newStyle.normalTint = sf::Color(255, 255, 255);
            newStyle.selectedTint = sf::Color(255, 220, 100);
            newStyle.disabledTint = sf::Color(100, 100, 100);
            break;

        case Preset::Disabled:
            newStyle.normalText = sf::Color(120, 120, 120);
            newStyle.selectedText = sf::Color(120, 120, 120);
            newStyle.disabledText = sf::Color(120, 120, 120);

            newStyle.normalTint = sf::Color(100, 100, 100);
            newStyle.selectedTint = sf::Color(100, 100, 100);
            newStyle.disabledTint = sf::Color(100, 100, 100);
            break;

        case Preset::Danger:
            newStyle.normalText = sf::Color(255, 130, 130);
            newStyle.selectedText = sf::Color(255, 70, 70);
            newStyle.disabledText = sf::Color(120, 80, 80);

            newStyle.normalTint = sf::Color(200, 120, 120);
            newStyle.selectedTint = sf::Color(255, 150, 150);
            newStyle.disabledTint = sf::Color(100, 100, 100);
            break;

        case Preset::Success:
            newStyle.normalText = sf::Color(150, 230, 150);
            newStyle.selectedText = sf::Color(100, 255, 100);
            newStyle.disabledText = sf::Color(100, 120, 100);

            newStyle.normalTint = sf::Color(150, 200, 150);
            newStyle.selectedTint = sf::Color(180, 255, 180);
            newStyle.disabledTint = sf::Color(100, 100, 100);
            break;
        }

    setStyle(newStyle);
}


// Drawing
void TextField::draw(
    sf::RenderTarget& target,
    sf::RenderStates states
) const
{
    NineSlice::draw(target, states);
    target.draw(text, states);
}
