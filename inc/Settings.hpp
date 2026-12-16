#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>

enum class SettingID : uint16_t
{
    MasterValume,
    MusicValume,
    EffectsValume,
    Count
};


class Settings
{
private:
    const static std::size_t SIZE = static_cast<std::size_t>(SettingID::Count);
    using Setting = std::uint16_t;
    std::array<Setting, SIZE> settings{};

    const std::filesystem::path settingspath = "../assets/settings/settings.dat";

    friend class Game;

    bool open();
    bool save();
public:
    Setting getSetting(SettingID id);
    void setSetting(SettingID id, Setting value);
};

bool Settings::open()
{
    std::ifstream file(settingspath, std::ios::binary);

    if (!file)
        return false;

    std::array<Setting, SIZE> loadedSettings;

    file.read(
        reinterpret_cast<char*>(loadedSettings.data()),
        static_cast<std::streamsize>(
            loadedSettings.size() * sizeof(Setting)
        )
    );

    if (!file || file.peek() != std::ifstream::traits_type::eof())
        return false;

    settings = loadedSettings;

    return true;
}

bool Settings::save()
{
    std::ofstream file(settingspath, std::ios::binary);

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(settings.data()),
        static_cast<std::streamsize>(
            settings.size() * sizeof(Setting)
        )
    );

    return file.good();
}