#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>

enum class ValueID : std::uint16_t
{
    PlayerX,
    PlayerY,
    RoomID,
    Level,
    XP,
    Count
};

class Values
{
private:
    static constexpr std::size_t SIZE =
        static_cast<std::size_t>(ValueID::Count);

    using Value = std::uint32_t;

    std::array<Value, SIZE> values{};

    friend class SaveSystem;

    bool open(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path);
    static bool createTemplate(const std::filesystem::path& path);

public:
    Value getSetting(ValueID id) const;
    void setSetting(ValueID id, Value value);
};

bool Values::open(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);

    if (!file)
        return false;

    std::array<Value, SIZE> loadedValues;

    file.read(
        reinterpret_cast<char*>(loadedValues.data()),
        static_cast<std::streamsize>(
            loadedValues.size() * sizeof(Value)
        )
    );

    if (!file || file.peek() != std::ifstream::traits_type::eof())
        return false;

    values = loadedValues;

    return true;
}

bool Values::save(const std::filesystem::path& path)
{
    std::ofstream file(path, std::ios::binary);

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(values.data()),
        static_cast<std::streamsize>(
            values.size() * sizeof(Value)
        )
    );

    return file.good();
}

bool Values::createTemplate(const std::filesystem::path& path)
{
    std::ofstream file(path, std::ios::binary);

    if (!file)
        return false;

    std::array<Value, SIZE> templateValues{};

    file.write(
        reinterpret_cast<const char*>(templateValues.data()),
        static_cast<std::streamsize>(
            templateValues.size() * sizeof(Value)
        )
    );

    return file.good();
}