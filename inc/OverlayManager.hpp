#pragma once

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include <type_traits>
#include <vector>

#include "ResourceSingletons.hpp"
#include "ResourceIDs.hpp"
#include "Utility.hpp"

// Forward declarations.
class GameContext;
struct RenderContext;

#define OVERLAY_LIST(X) \
    X(Dialog, DialogUI) \
    X(Particle, ParticleOverlay) \
    X(Inventory, InventoryUI) \
    X(Map, MapUI) \
    X(Pause, PauseUI) \
    X(Navigator, NavigatorUI)


#define ENUM_ENTRY(name, className) name,

enum class OverlayType
{
    OVERLAY_LIST(ENUM_ENTRY)
    Count
};

#undef ENUM_ENTRY

constexpr std::size_t OVERLAY_COUNT =
    static_cast<std::size_t>(OverlayType::Count);


class Overlay
{
public:
    virtual ~Overlay() = default;

    virtual void init(GameContext& context);
    virtual void update(GameContext& context);
    virtual void draw(RenderContext& context);

    bool isActive() const;
    void setActive(bool value);

    bool pausesWorld() const;

protected:
    bool active = false;
    bool pauseWorld = false;
};

class PauseUI : public Overlay
{
private:
    sf::RectangleShape background;
    std::shared_ptr<sf::Texture> overlaytex;
    sf::Sprite sprite;

public:
    PauseUI();

    void draw(RenderContext& context) override;
};


struct ParticleData
{
    TextureID texture{TextureID::None};
    int count{10};
    sf::Vector2f directional_speed{0.f, 1.f};
    std::uint8_t opacity = 255;
};

class ParticleOverlay : public Overlay
{
private:
    ParticleData data{};

    std::shared_ptr<sf::Texture> texture;
    sf::VertexArray vertexarray{sf::PrimitiveType::Triangles};

    std::vector<sf::Vector2f> positions;
    sf::Vector2f texturesize{};

    std::mt19937 gen{std::random_device{}()};
    std::uniform_real_distribution<float> distX;
    std::uniform_real_distribution<float> distY;
    std::uniform_real_distribution<float> chance;

    void updateVertexArray();
    sf::Vector2f generateSpawn();

public:
    ParticleOverlay();

    void set(const ParticleData newData);

    void update(GameContext& context) override;
    void draw(RenderContext& context) override;
};


class DialogUI : public Overlay
{};

class InventoryUI : public Overlay
{};

class MapUI : public Overlay
{};

class NavigatorUI : public Overlay
{
private:
    sf::Font font;

    enum class MenuOptions : std::uint8_t
    {
    Return,
    StartMenu,
    Settings,
    SavesBrowser,
    QuitDontSave,
    QuitAndSave,
    Count
    };

    static constexpr std::size_t SIZE =
        static_cast<std::size_t>(MenuOptions::Count);

    std::array<TextField, SIZE> menuOptions;

    std::array<std::string, SIZE> menuStrings{
        "Return",
        "Start Menu",
        "Settings",
        "Save Browser",
        "Quit Without Saving",
        "Quit And Save"
    };

    // Currently selected entry
    std::size_t selectedIndex = 0;

    // Layout
    float startX = 100.0f;
    float startY = 100.0f;
    float spacing = 80.0f;

    // Navigation
    void moveUp();
    void moveDown();

    void moveLeft();
    void moveRight();

    void updateSelection();

    void select(GameContext& context);

    static constexpr std::size_t index(MenuOptions option)
    {
        return static_cast<std::size_t>(option);
    }

public:
    NavigatorUI();

    void update(GameContext& context) override;
    void draw(RenderContext& context) override;
};


struct OverlayRule
{
    OverlayType type;
    bool constructed = false;
    bool allowed = true;
};

class OverlayRuleset
{
private:
    std::vector<OverlayRule> rules;

public:
    void add(
        OverlayType type,
        bool constructed,
        bool allowed = true);

    const OverlayRule* getRule(OverlayType type) const;
};


class OverlayManager
{
private:
    struct Slot
    {
        std::unique_ptr<Overlay> instance;
    };

    using Factory = std::function<std::unique_ptr<Overlay>()>;

    GameContext* context = nullptr;

    std::vector<Slot> slots;
    std::vector<Factory> factories;

    std::vector<OverlayType> gameInitialized;
    OverlayRuleset currentRuleset;

    std::vector<OverlayType> pendingRemovals;

    bool initialized = false;
    bool iterating = false;

    // Registration.
    void registerAllOverlays();

    // Internal helpers.
    static constexpr std::size_t indexOf(OverlayType type);

    template<typename T>
    static constexpr OverlayType getOverlayType();

    bool isAllowed(OverlayType type) const;
    bool isGameInitialized(OverlayType type) const;

    void createInstance(OverlayType type);
    void destroySlot(OverlayType type);
    void flushRemovals();

public:
    OverlayManager();

    ~OverlayManager() = default;

    OverlayManager(const OverlayManager&) = delete;
    OverlayManager& operator=(const OverlayManager&) = delete;

    // Initialization.
    void initialize(GameContext& context);

    // Ruleset.
    void applyRuleset(const OverlayRuleset& newRuleset);

    // Access.
    template<typename T>
    T* get()
    {
        static_assert(
            std::is_base_of_v<Overlay, T>,
            "T must inherit from Overlay"
        );

        constexpr OverlayType type = getOverlayType<T>();

        return static_cast<T*>(get(type));
    }

    template<typename T>
    T* getOrCreate()
    {
        const OverlayType type = getOverlayType<T>();

        if (!initialized || !isAllowed(type))
            return nullptr;

        createInstance(type);

        return static_cast<T*>(slots[indexOf(type)].instance.get());
    }

    Overlay* get(OverlayType type);
    Overlay* getOrCreate(OverlayType type);

    // Activation.
    template<typename T>
    void activate()
    {
        if (auto* overlay = get<T>())
            overlay->setActive(true);
    }

    template<typename T>
    void deactivate()
    {
        if (auto* overlay = get<T>())
            overlay->setActive(false);
    }

    template<typename T>
    void toggle()
    {
        if (auto* overlay = get<T>())
            overlay->setActive(!overlay->isActive());
    }

    void activate(OverlayType type);
    void deactivate(OverlayType type);
    void toggle(OverlayType type);

    bool isActive(OverlayType type);

    void deactivateAll();

    // Removal.
    void remove(OverlayType type);

    // Update and draw.
    void update();
    void draw(RenderContext& context);

    // World pause.
    bool isWorldPaused() const;

    // Cleanup.
    void clear();
};


constexpr std::size_t OverlayManager::indexOf(OverlayType type)
{
    return static_cast<std::size_t>(type);
}

template<typename T>
constexpr OverlayType OverlayManager::getOverlayType()
{
    #define TYPE_CHECK(name, className) \
        if constexpr (std::is_same_v<T, className>) \
            return OverlayType::name; \
        else

    OVERLAY_LIST(TYPE_CHECK)
    {
        static_assert(
            !std::is_same_v<T, T>,
            "Overlay type is not registered in OVERLAY_LIST"
        );
    }

    #undef TYPE_CHECK

    return OverlayType::Count;
}
