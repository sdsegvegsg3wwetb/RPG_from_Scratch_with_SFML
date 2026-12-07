#include "OverlayManager.hpp"

#include <utility>

// ============================================================
// OVERLAY BASE CLASS
// ============================================================

void Overlay::init(GameContext& context)
{}

void Overlay::update(GameContext& context)
{}

void Overlay::draw(RenderContext& context)
{}

bool Overlay::isActive() const
{
    return active;
}

void Overlay::setActive(bool value)
{
    active = value;
}

bool Overlay::pausesWorld() const
{
    return pauseWorld;
}


// ============================================================
// OVERLAY RULESET
// ============================================================

void OverlayRuleset::add(
    OverlayType type,
    bool constructed,
    bool allowed)
{
    rules.push_back({type, constructed, allowed});
}

const OverlayRule* OverlayRuleset::getRule(OverlayType type) const
{
    // Latest rule wins.
    for (auto it = rules.rbegin(); it != rules.rend(); ++it)
    {
        if (it->type == type)
            return &(*it);
    }

    static const OverlayRule defaultRule{
        OverlayType::Count,
        false,
        true
    };

    return &defaultRule;
}


// ============================================================
// OVERLAY MANAGER
// ============================================================

OverlayManager::OverlayManager()
    : slots(OVERLAY_COUNT),
      factories(OVERLAY_COUNT),
      gameInitialized{OverlayType::Pause}
{}


// ------------------------------------------------------------
// INITIALIZATION
// ------------------------------------------------------------

void OverlayManager::initialize(GameContext& context)
{
    this->context = &context;

    registerAllOverlays();

    initialized = true;

    // Construct overlays that exist for the entire game.
    for (OverlayType type : gameInitialized)
        createInstance(type);
}


// ------------------------------------------------------------
// RULESET
// ------------------------------------------------------------

void OverlayManager::applyRuleset(const OverlayRuleset& newRuleset)
{
    currentRuleset = newRuleset;

    if (!initialized)
        return;

    for (std::size_t i = 0; i < slots.size(); ++i)
    {
        const OverlayType type = static_cast<OverlayType>(i);

        const OverlayRule* rule = currentRuleset.getRule(type);

        // Destroy disallowed overlays unless permanent.
        if (!rule->allowed)
        {
            if (!isGameInitialized(type))
                destroySlot(type);

            continue;
        }

        // Construct overlays requested by the ruleset.
        if (rule->constructed)
            createInstance(type);
    }
}


// ------------------------------------------------------------
// ACCESS
// ------------------------------------------------------------

Overlay* OverlayManager::get(OverlayType type)
{
    if (!initialized || !isAllowed(type))
        return nullptr;

    return slots[indexOf(type)].instance.get();
}


// ------------------------------------------------------------
// ACTIVATION
// ------------------------------------------------------------

void OverlayManager::activate(OverlayType type)
{
    if (auto* overlay = get(type))
        overlay->setActive(true);
}

Overlay* OverlayManager::getOrCreate(OverlayType type)
{
    if (!initialized || !isAllowed(type))
        return nullptr;

    Slot& slot = slots[indexOf(type)];

    if (!slot.instance)
        createInstance(type);

    return slot.instance.get();
}

void OverlayManager::deactivate(OverlayType type)
{
    if (auto* overlay = get(type))
        overlay->setActive(false);
}

void OverlayManager::toggle(OverlayType type)
{
    if (auto* overlay = get(type))
        overlay->setActive(!overlay->isActive());
}

bool OverlayManager::isActive(OverlayType type)
{
    if (auto* overlay = get(type))
        return overlay->isActive();

    return false;
}

void OverlayManager::deactivateAll()
{
    for (auto& slot : slots)
    {
        if (slot.instance)
            slot.instance->setActive(false);
    }
}


// ------------------------------------------------------------
// REMOVAL
// ------------------------------------------------------------

void OverlayManager::remove(OverlayType type)
{
    if (indexOf(type) >= slots.size())
        return;

    // Permanent overlays cannot be removed.
    if (isGameInitialized(type))
        return;

    if (iterating)
    {
        pendingRemovals.push_back(type);
        return;
    }

    destroySlot(type);
}


// ------------------------------------------------------------
// UPDATE AND DRAW
// ------------------------------------------------------------

void OverlayManager::update()
{
    if (!initialized)
        return;

    iterating = true;

    for (auto& slot : slots)
    {
        if (!slot.instance || !slot.instance->isActive())
            continue;

        slot.instance->update(*context);
    }

    iterating = false;

    flushRemovals();
}

void OverlayManager::draw(RenderContext& context)
{
    if (!initialized)
        return;

    iterating = true;

    for (auto& slot : slots)
    {
        if (!slot.instance || !slot.instance->isActive())
            continue;

        slot.instance->draw(context);
    }

    iterating = false;

    flushRemovals();
}


// ------------------------------------------------------------
// WORLD PAUSE
// ------------------------------------------------------------

bool OverlayManager::isWorldPaused() const
{
    for (const auto& slot : slots)
    {
        if (slot.instance &&
            slot.instance->isActive() &&
            slot.instance->pausesWorld())
        {
            return true;
        }
    }

    return false;
}


// ------------------------------------------------------------
// CLEANUP
// ------------------------------------------------------------

void OverlayManager::clear()
{
    pendingRemovals.clear();

    for (auto& slot : slots)
        slot.instance.reset();

    initialized = false;
    iterating = false;
    context = nullptr;
}


// ============================================================
// REGISTRATION
// ============================================================

void OverlayManager::registerAllOverlays()
{
    #define REGISTER_OVERLAY(name, className) \
        factories[indexOf(OverlayType::name)] = []() \
        { \
            return std::make_unique<className>(); \
        };

    OVERLAY_LIST(REGISTER_OVERLAY)

    #undef REGISTER_OVERLAY
}


// ============================================================
// INTERNAL HELPERS
// ============================================================

bool OverlayManager::isAllowed(OverlayType type) const
{
    if (indexOf(type) >= slots.size())
        return false;

    const OverlayRule* rule = currentRuleset.getRule(type);

    return rule && rule->allowed;
}

bool OverlayManager::isGameInitialized(OverlayType type) const
{
    for (OverlayType initializedType : gameInitialized)
    {
        if (initializedType == type)
            return true;
    }

    return false;
}

void OverlayManager::createInstance(OverlayType type)
{
    if (indexOf(type) >= slots.size())
        return;

    Slot& slot = slots[indexOf(type)];

    if (slot.instance)
        return;

    Factory& factory = factories[indexOf(type)];

    if (!factory)
        return;

    slot.instance = factory();

    if (slot.instance)
        slot.instance->init(*context);
}

void OverlayManager::destroySlot(OverlayType type)
{
    if (indexOf(type) >= slots.size())
        return;

    // Absolute protection for permanent overlays.
    if (isGameInitialized(type))
        return;

    slots[indexOf(type)].instance.reset();
}

void OverlayManager::flushRemovals()
{
    for (OverlayType type : pendingRemovals)
        destroySlot(type);

    pendingRemovals.clear();
}
