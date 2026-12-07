#pragma once

#include <vector>
#include <memory>
#include <cstdint>
#include <algorithm>
#include <stdexcept>
#include <type_traits>

#include <SFML/Graphics.hpp>

#include "TextureRegistry.hpp"
#include "Utility.hpp"
#include "TextureID.hpp"
#include "Context.hpp"

class GameContext;
struct RenderContext;

// Keep enum and factory registration in the same order.
#define OVERLAY_LIST(X) \
    X(Dialog, DialogUI) \
    X(Inventory, InventoryUI) \
    X(Map, MapUI) \
    X(Pause, PauseUI)

enum class OverlayType : std::uint8_t
{
#define GENERATE_ENUM(name, type) name,
    OVERLAY_LIST(GENERATE_ENUM)
#undef GENERATE_ENUM

    Count
};

class Overlay
{
private:
    bool pauseWorld;
    bool active = false;

public:
    explicit Overlay(bool pauseWorld = true)
        : pauseWorld(pauseWorld)
    {}

    virtual ~Overlay() = default;

    virtual void init(GameContext& context) {}
    virtual void update(GameContext& context) {}
    virtual void draw(RenderContext& context) {}

    bool getPauseWorld() const
    {
        return pauseWorld;
    }

    bool getActive() const
    {
        return active;
    }

    void setActive(bool value) { active = value; }
    void toggleActive() { active = !active; }
};

struct OverlayPolicy
{
    std::vector<OverlayType> allowedOverlays;

    bool allows(OverlayType type) const
    {
        return std::find(
            allowedOverlays.begin(),
            allowedOverlays.end(),
            type
        ) != allowedOverlays.end();
    }
};

class DialogUI : public Overlay
{
public:
    DialogUI()
        : Overlay(true)
    {}

    void update(GameContext& context) override
    {

    }
};

class ParticleOverlay : public Overlay
{
public:
    ParticleOverlay()
        : Overlay(false)
    {}
};

class InventoryUI : public Overlay
{
public:
    InventoryUI()
        : Overlay(true)
    {}
};

class MapUI : public Overlay
{
public:
    MapUI()
        : Overlay(true)
    {}
};

class PauseUI : public Overlay
{
private:
    sf::Vector2f size = {800.f, 600.f};
    sf::RectangleShape background;
    std::shared_ptr<sf::Texture> overlaytex;
    sf::Sprite sprite;

public:
    PauseUI()
        : Overlay(true),
          overlaytex(TextureRegistry::get().getTexture(TextureID::PauseUIT)),
          sprite(*overlaytex),
          background(size)
    {
        background.setFillColor(sf::Color(0, 0, 0, 130));
        sf::Vector2f textureSize(overlaytex->getSize());
        sprite.setOrigin(textureSize / 2.f);
        sprite.setPosition({400.f, 300.f});
    }

    void draw(RenderContext& context) override
    {
        context.target.draw(background);
        context.target.draw(sprite);
    }
};

class EscapeUI : public Overlay
{
public:
    EscapeUI()
        : Overlay(true)
    {}
};

using OverlayFactory = std::unique_ptr<Overlay>(*)();

class OverlayManager
{
private:
    GameContext* context = nullptr;

    std::vector<OverlayType> pendingRemovals;
    std::vector<std::unique_ptr<Overlay>> overlays;
    std::vector<OverlayFactory> factories;

    OverlayPolicy active_overlaypolicy;

    sf::View view;

public:
    OverlayManager()
        :  view(sf::FloatRect{{0.f, 0.f}, {800.f, 600.f}})
    {
    }

    void init(GameContext& arg_context)
    {
        factories.clear();
        
#define REGISTER_FACTORY(name, type) \
        factories.push_back([]() -> std::unique_ptr<Overlay> \
        { \
            return std::make_unique<type>(); \
        });

        OVERLAY_LIST(REGISTER_FACTORY)

#undef REGISTER_FACTORY

        overlays.resize(static_cast<std::size_t>(OverlayType::Count));
        context = &arg_context;

        active_overlaypolicy = OverlayPolicy{{OverlayType::Pause,OverlayType::Dialog}};
    }

    void updatePolicy(const OverlayPolicy& policy)
    {
        active_overlaypolicy = policy;

        for (std::size_t i = 0; i < overlays.size(); ++i)
        {
            if (overlays[i] &&
                !active_overlaypolicy.allows(static_cast<OverlayType>(i)))
            {
                overlays[i].reset();
            }
        }
    }

    void update()
    {
        for (auto& overlay : overlays)
        {
            if (overlay && overlay->getActive())
                overlay->update(*context);
        }
        for (OverlayType type : pendingRemovals)
        {
            remove(type);
        }

        pendingRemovals.clear();
    }

    void draw(RenderContext& rcontext)
    {
        const sf::View oldView = rcontext.target.getView();

        rcontext.target.setView(view);

        for (auto& overlay : overlays)
        {
            if (overlay && overlay->getActive())
                overlay->draw(rcontext);
        }

        rcontext.target.setView(oldView);
    }

    bool isWorldPaused() const
    {
        for (const auto& overlay : overlays)
        {
            if (overlay &&
            overlay->getActive() &&
            overlay->getPauseWorld())
            {
                return true;
            }
        }

        return false;
    }

    template<typename T>
    static constexpr OverlayType getOverlayType()
    {
    #define MATCH_TYPE(name, type) \
        else if constexpr (std::is_same_v<T, type>) \
            return OverlayType::name;

        if constexpr (false) {}
        OVERLAY_LIST(MATCH_TYPE)
        else
            static_assert(!std::is_same_v<T, T>,
                "T is not a registered overlay type");

    #undef MATCH_TYPE
    }

    template<typename T>
    T* create()
    {
        constexpr auto type = getOverlayType<T>();
        const auto index = static_cast<std::size_t>(type);

        if (!active_overlaypolicy.allows(type))
            return nullptr;

        if (!overlays[index])
        {
            auto overlay = factories[index]();
            if (!overlay)
                return nullptr;

            overlay->init(*context);
            overlays[index] = std::move(overlay);
        }

        return static_cast<T*>(overlays[index].get());
    }

    template<typename T>
    T* get()
    {
        constexpr auto type = getOverlayType<T>();
        const auto index = static_cast<std::size_t>(type);

        return static_cast<T*>(overlays[index].get());
    }

    void requestRemove(OverlayType type)
    {
        pendingRemovals.push_back(type);
    }

    void clear()
    {
        for (auto& overlay : overlays)
            overlay.reset();
        pendingRemovals.clear();
    }

private:
    void remove(OverlayType type)
    {
        const auto index = static_cast<std::size_t>(type);

        if (index < overlays.size())
            overlays[index].reset();
    }
};
