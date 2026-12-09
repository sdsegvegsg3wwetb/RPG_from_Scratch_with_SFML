#pragma once

#include <SFML/Audio.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <algorithm>

enum class LoadPolicy
{
    Preloaded,
    Lazy
};

#define SOUND_LIST \
    X(StartRoom, "startroom.mp3", Lazy) \
    X(Button,    "button.wav",    Preloaded)

enum class SoundID : std::uint16_t
{
    #define X(name, path, policy) name,
        SOUND_LIST
    #undef X

    Count
};

class SoundPlayer
{
private:

    static constexpr std::size_t SOUND_COUNT =
        static_cast<std::size_t>(SoundID::Count);

    struct SoundData
    {
        std::string path;
        LoadPolicy policy = LoadPolicy::Lazy;
        float local_valume = 100.f;

        std::optional<sf::SoundBuffer> buffer;
        std::unique_ptr<sf::Sound> sound;

        std::size_t references = 0;
    };

    float mastervalume = 100.f;

    std::array<SoundData, SOUND_COUNT> sounds;

    const std::filesystem::path assetDirectory = "../assets/sounds";

    static constexpr std::size_t index(SoundID id)
    {
        return static_cast<std::size_t>(id);
    }

    bool validID(SoundID id) const
    {
        return index(id) < SOUND_COUNT;
    }

    bool load(SoundID id)
    {
        if (!validID(id))
            return false;

        auto& data = sounds[index(id)];

        if (data.sound)
            return true;

        const std::filesystem::path fullPath =
            assetDirectory / data.path;

        data.buffer.emplace();

        if (!data.buffer->loadFromFile(fullPath))
        {
            data.buffer.reset();
            return false;
        }

        data.sound = std::make_unique<sf::Sound>(*data.buffer);

        return true;
    }

    friend class Game;
    void init()
    {
        #define X(name, file, loadPolicy)                              \
            do                                                         \
            {                                                          \
                constexpr SoundID id = SoundID::name;                  \
                constexpr LoadPolicy policy = LoadPolicy::loadPolicy;  \
                                                                       \
                auto& data = sounds[index(id)];                        \
                data.path = file;                                      \
                data.policy = policy;                                  \
                                                                       \
                if constexpr (policy == LoadPolicy::Preloaded)         \
                {                                                      \
                    if (!load(id))                                     \
                    {                                                  \
                        throw std::runtime_error(                      \
                            "Failed to load sound: " +                 \
                            (assetDirectory / data.path).string()      \
                        );                                             \
                    }                                                  \
                }                                                      \
            } while (false);

        SOUND_LIST

        #undef X
    }

    void acquire(SoundID id)
    {
        if (!load(id))
            throw std::runtime_error("Failed to load sound");

        ++sounds[index(id)].references;
    }

    void release(SoundID id)
    {
        if (!validID(id))
            return;

        auto& data = sounds[index(id)];

        if (data.references == 0)
            return;

        --data.references;

        if (data.references == 0 &&
            data.policy == LoadPolicy::Lazy)
        {
            unload(id);
        }
    }

    void unload(SoundID id)
    {
        if (!validID(id))
            return;

        const auto i = index(id);
        auto& data = sounds[i];

        if (data.policy == LoadPolicy::Preloaded)
            return;

        if (data.sound)
            data.sound->stop();

        data.sound.reset();
        data.buffer.reset();
    }

public:

    class LoadedSound
    {

    private:

        SoundPlayer* player;
        SoundID id;
        
    public:

        LoadedSound(SoundPlayer& player, SoundID id)
            : player(&player), id(id)
        {
            player.acquire(id);
        }

    public:

        ~LoadedSound()
        {
            if (player)
                player->release(id);
        }

        LoadedSound(const LoadedSound&) = delete;
        LoadedSound& operator=(const LoadedSound&) = delete;

        void play()
        {
            player->play(id);
        }

        void pause()
        {
            player->pause(id);
        }

        void stop()
        {
            player->stop(id);
        }

        void setVolume(float volume)
        {
            player->setVolume(id, volume);
        }

        void setLooping(bool looping)
        {
            player->setLooping(id, looping);
        }
    };

    LoadedSound loadScoped(SoundID id)
    {
        return LoadedSound(*this, id);
    }

    bool play(SoundID id)
    {
        if (!load(id))
            return false;

        auto& data = sounds[index(id)];

        auto& valume = data.local_valume;

        const float total_valume = mastervalume * valume / 100.f;

        data.sound->setVolume(total_valume);
        data.sound->play();

        return true;
    }

    void pause(SoundID id)
    {
        if (!validID(id))
            return;

        auto& sound = sounds[index(id)].sound;

        if (sound)
            sound->pause();
    }

    void stop(SoundID id)
    {
        if (!validID(id))
            return;

        auto& sound = sounds[index(id)].sound;

        if (sound)
            sound->stop();
    }

    void setVolume(SoundID id, float argvolume)
    {
        if (!validID(id))
            return;

        auto& valume = sounds[index(id)].local_valume;

        valume = argvolume;
    }

    void setLooping(SoundID id, bool looping)
    {
        if (!validID(id))
            return;

        auto& sound = sounds[index(id)].sound;

        if (sound)
            sound->setLooping(looping);
    }


    bool isLoaded(SoundID id) const
    {
        if (!validID(id))
            return false;

        return sounds[index(id)].sound != nullptr;
    }

    std::size_t referenceCount(SoundID id) const
    {
        if (!validID(id))
            return 0;

        return sounds[index(id)].references;
    }

    bool preload(SoundID id)
    {
        return load(id);
    }

    void setMasterValume(float value)
    {
        mastervalume = std::clamp(value, 0.f, 100.f);
    }

    float getMasterValume() const
    {
        return mastervalume;
    }
};
