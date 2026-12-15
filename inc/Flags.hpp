
#pragma once

#include <cstdint>
#include <vector>
#include <filesystem>

enum class FlagID : uint16_t
{
    PlayerX = 0,
    PlayerY,
    PlayerHealth,
    IsAlive,
    IsVisible,
    Count
};

using Flag = uint8_t;

class SaveSystem;

class Flags
{
private:
    std::array<Flag,static_cast<size_t>(FlagID::Count)> flags;

    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;
    bool createDefault(const std::filesystem::path& path) const;

    friend class SaveSystem;

public:
    Flag getFlag(FlagID id) const;
    void setFlag(FlagID id, Flag value);
};
