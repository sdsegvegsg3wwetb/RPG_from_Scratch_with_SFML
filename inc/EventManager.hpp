#pragma once
#include "ResourceIDs.hpp"
#include <algorithm>
#include <cstdint>
#include <functional>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>
#include <string>

///Events
struct SceneSwitchRequest
{
    SceneID id;
};

struct RoomSwitchRequest
{
    RoomID id;
    sf::Vector2i playerpos;
};

struct SaveGameRequest
{
};

class EventManager
{
public:
    using EventID = std::uint64_t;

    class Subscription
    {
        friend class EventManager;

    private:
        EventManager* manager = nullptr;
        std::type_index eventType{typeid(void)};
        EventID id = 0;

        Subscription(EventManager* manager,
                     std::type_index eventType,
                     EventID id)
            : manager(manager), eventType(eventType), id(id)
        {
        }

    public:
        Subscription() = default;

        Subscription(const Subscription&) = delete;
        Subscription& operator=(const Subscription&) = delete;

        Subscription(Subscription&& other) noexcept
            : manager(std::exchange(other.manager, nullptr)),
              eventType(other.eventType),
              id(other.id)
        {
        }

        Subscription& operator=(Subscription&& other) noexcept
        {
            if (this != &other)
            {
                reset();

                manager = std::exchange(other.manager, nullptr);
                eventType = other.eventType;
                id = other.id;
            }

            return *this;
        }

        ~Subscription()
        {
            reset();
        }

        void reset()
        {
            if (manager)
            {
                manager->unsubscribe(eventType, id);
                manager = nullptr;
            }
        }
    };

private:
    struct Listener
    {
        EventID id;
        std::string listenerdevname;
        std::function<void(const void*)> callback;
    };

    std::unordered_map<std::type_index, std::vector<Listener>> listeners;

    EventID nextID = 1;

    void unsubscribe(std::type_index type, EventID id)
    {
        auto it = listeners.find(type);

        if (it == listeners.end())
            return;

        auto& entries = it->second;

        std::erase_if(entries, [id](const Listener& listener)
        {
            return listener.id == id;
        });

        if (entries.empty())
            listeners.erase(it);
    }

    bool isSubscribed(std::type_index type, EventID id) const
    {
        auto it = listeners.find(type);

        if (it == listeners.end())
            return false;

        return std::any_of(
            it->second.begin(),
            it->second.end(),
            [id](const Listener& listener)
            {
                return listener.id == id;
            }
        );
    }

public:
    template<typename Event, typename Callback>
    Subscription subscribe(std::string callbackerdevname, Callback&& callback)
    {
        const std::type_index type(typeid(Event));
        const EventID id = nextID++;

        listeners[type].push_back({
            id,
            std::move(callbackerdevname),
            [fn = std::forward<Callback>(callback)](const void* event)
            {
                fn(*static_cast<const Event*>(event));
            }
        });

        return Subscription(this, type, id);
    }

    template<typename Event>
    void publish(const Event& event)
    {
        const std::type_index type(typeid(Event));

        auto it = listeners.find(type);

        if (it == listeners.end())
            return;

        // Copy listeners so callbacks can subscribe/unsubscribe safely.
        auto snapshot = it->second;

        for (const auto& listener : snapshot)
        {
            if (isSubscribed(type, listener.id))
                listener.callback(&event);
        }
    }
};