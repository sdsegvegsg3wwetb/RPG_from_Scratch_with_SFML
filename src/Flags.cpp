#include "Flags.hpp"
#include "iostream"
#include <fstream>

bool Flags::load(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);

    if (!file)
        return false;

    std::vector<Flag> loadedFlags(
        static_cast<uint16_t>(FlagID::Count), 0
    );

    file.read(
        reinterpret_cast<char*>(loadedFlags.data()),
        static_cast<std::streamsize>(loadedFlags.size())
    );

    if (!file || file.peek() != std::ifstream::traits_type::eof())
        return false;

    flags = std::move(loadedFlags);

    return true;
}

bool Flags::save(const std::filesystem::path& path) const
{
    std::ofstream file(
        path,
        std::ios::binary | std::ios::trunc
    );

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(flags.data()),
        static_cast<std::streamsize>(flags.size())
    );

    file.close();

    return file.good();
}

bool Flags::createDefault(const std::filesystem::path& path) const
{
    std::vector<Flag> default_flags(
        static_cast<uint16_t>(FlagID::Count), 0
    );

    // Set default values here if necessary.

    std::ofstream file(
        path,
        std::ios::binary | std::ios::trunc
    );

    if (!file)
        return false;

    file.write(
        reinterpret_cast<const char*>(default_flags.data()),
        static_cast<std::streamsize>(default_flags.size())
    );

    std::cout << "[Flags::createDefault] created DefaultFlags succesfully\n";

    return file.good();
}

Flag Flags::getFlag(FlagID id) const
{
    return flags.at(static_cast<uint16_t>(id));
}

void Flags::setFlag(FlagID id, Flag value)
{
    flags.at(static_cast<uint16_t>(id)) = value;
}
