#include "SaveSystem.hpp"
#include "Debug.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <vector>
#include <utility>

// Initialization
bool SaveSystem::init()
{
    Debug::log("Initializing SaveSystem...");

    try
    {
        if (Create_Default::Enabled)
        {
            if (!createDefault())
            {
                Debug::log("Failed to create Default template!");
                return false;
            }
        }

        if (!loadSaveRegistry())
        {
            Debug::log("Failed to load save registry!");
            return false;
        }

        if (!validateSaveRegistry())
        {
            Debug::log("Save registry validation failed!");
            return false;
        }

        if (!loadCurrentSave())
        {
            Debug::log("Failed to load current save!");
            return false;
        }

        Debug::log("SaveSystem initialized successfully!");
        Debug::log("Registered saves: ", savefoldernames.size());
        Debug::log("Current save ID: ", static_cast<int>(current_save));

        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Filesystem error during initialization: ", e.what());
        return false;
    }
}


// Registry loading
bool SaveSystem::loadSaveRegistry()
{
    const auto initPath = savePath / initFile;

    Debug::log(
        "Reading init file: ",
        std::filesystem::absolute(initPath).string()
    );

    std::ifstream file(initPath);

    if (!file)
    {
        Debug::log("Could not open init.dat!");
        return false;
    }

    unsigned int loadedCurrent = 0;

    if (!(file >> loadedCurrent) || loadedCurrent > 255)
    {
        Debug::log("Invalid current save ID!");
        return false;
    }

    std::unordered_map<uint8_t, std::string> loadedSaves;

    std::string line;

    std::getline(file, line);

    while (std::getline(file, line))
    {
        if (line.empty())
            continue;

        std::istringstream stream(line);

        unsigned int index = 0;

        if (!(stream >> index) || index > 255)
        {
            Debug::log("Invalid save ID in init.dat!");
            return false;
        }

        std::string name;
        std::getline(stream >> std::ws, name);

        if (!isValidSaveName(name))
        {
            Debug::log("Invalid save name: ", name);
            return false;
        }

        const auto id = static_cast<uint8_t>(index);

        if (loadedSaves.find(id) != loadedSaves.end())
        {
            Debug::log("Duplicate save ID: ", index);
            return false;
        }

        for (const auto& [existingID, existingName] : loadedSaves)
        {
            if (existingName == name)
            {
                Debug::log("Duplicate save name: ", name);
                return false;
            }
        }

        const auto folder = savePath / name;

        if (!std::filesystem::is_directory(folder) ||
            !std::filesystem::is_regular_file(folder / flagsFile))
        {
            Debug::log("Invalid save folder: ", name);
            return false;
        }

        loadedSaves.emplace(id, name);
    }

    if (file.bad() ||
        loadedSaves.empty() ||
        loadedSaves.size() > MAX_SAVE_COUNT)
    {
        Debug::log("Invalid save registry!");
        return false;
    }

    const auto activeID = static_cast<uint8_t>(loadedCurrent);

    if (loadedSaves.find(activeID) == loadedSaves.end())
    {
        Debug::log("Current save ID does not exist!");
        return false;
    }

    savefoldernames = std::move(loadedSaves);
    current_save = activeID;

    return true;
}


// Registry validation
bool SaveSystem::validateSaveRegistry() const
{
    if (savefoldernames.empty() ||
        savefoldernames.size() > MAX_SAVE_COUNT)
    {
        return false;
    }

    if (!hasSave(current_save))
        return false;

    std::vector<std::string> names;
    names.reserve(savefoldernames.size());

    for (const auto& [id, name] : savefoldernames)
    {
        if (!isValidSaveName(name))
            return false;

        if (std::find(names.begin(), names.end(), name) != names.end())
            return false;

        names.push_back(name);

        const auto folder = savePath / name;

        if (!std::filesystem::is_directory(folder) ||
            !std::filesystem::is_regular_file(folder / flagsFile))
        {
            return false;
        }
    }

    return true;
}


// Save name validation
bool SaveSystem::isValidSaveName(const std::string& name) const
{
    if (name.empty() ||
        name == "." ||
        name == ".." ||
        name == "Default")
    {
        return false;
    }

    const std::filesystem::path path(name);

    if (path.has_parent_path() ||
        path.has_root_path() ||
        path.filename() != path)
    {
        return false;
    }

    if (name.find('/') != std::string::npos ||
        name.find('\\') != std::string::npos ||
        name.find('\n') != std::string::npos ||
        name.find('\r') != std::string::npos)
    {
        return false;
    }

    return true;
}


// Save name lookup
bool SaveSystem::isSaveNameRegistered(const std::string& name) const
{
    for (const auto& [id, existingName] : savefoldernames)
    {
        if (existingName == name)
            return true;
    }

    return false;
}


// Save name generation
std::string SaveSystem::generateSaveName(uint8_t index) const
{
    uint64_t number = index;

    while (true)
    {
        const std::string name = "save" + std::to_string(number);
        const auto path = savePath / name;

        if (!isSaveNameRegistered(name) &&
            !std::filesystem::exists(path))
        {
            return name;
        }

        ++number;
    }
}

// Save path lookup
std::filesystem::path SaveSystem::getSavePath(uint8_t index) const
{
    const auto it = savefoldernames.find(index);

    if (it == savefoldernames.end())
        return {};

    return savePath / it->second;
}


// Save folder creation
bool SaveSystem::createSaveFolder(const std::string& name)
{
    if (!isValidSaveName(name))
        return false;

    const auto destination = savePath / name;

    if (std::filesystem::exists(destination))
        return false;

    if (!std::filesystem::is_directory(defaultPath) ||
        !std::filesystem::is_regular_file(defaultPath / flagsFile))
    {
        Debug::log("Default save template does not exist!");
        return false;
    }

    std::filesystem::create_directories(savePath);

    std::filesystem::copy(
        defaultPath,
        destination,
        std::filesystem::copy_options::recursive
    );

    return true;
}

// Registry registration
bool SaveSystem::registerSave(
    uint8_t index,
    const std::string& name)
{
    if (savefoldernames.size() >= MAX_SAVE_COUNT)
        return false;

    if (hasSave(index) ||
        !isValidSaveName(name) ||
        isSaveNameRegistered(name))
    {
        return false;
    }

    return savefoldernames.emplace(index, name).second;
}


// Registry unregistration
void SaveSystem::unregisterSave(uint8_t index)
{
    savefoldernames.erase(index);
}


// Save creation
bool SaveSystem::createSave(
    uint8_t index,
    const std::string& name)
{
    if (savefoldernames.size() >= MAX_SAVE_COUNT ||
        hasSave(index))
    {
        return false;
    }

    try
    {
        const std::string finalName =
            name.empty() ? generateSaveName(index) : name;

        if (!isValidSaveName(finalName) ||
            isSaveNameRegistered(finalName))
        {
            return false;
        }

        if (!createSaveFolder(finalName))
            return false;

        if (!registerSave(index, finalName))
        {
            std::filesystem::remove_all(savePath / finalName);
            return false;
        }

        Debug::log(
            "Created save ID ",
            static_cast<int>(index),
            ": ",
            finalName
        );

        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to create save: ", e.what());
        return false;
    }
}


// Save folder removal
bool SaveSystem::removeSaveFolder(uint8_t index)
{
    const auto path = getSavePath(index);

    if (path.empty())
        return false;

    const auto removed = std::filesystem::remove_all(path);

    return removed > 0;
}


// Save deletion
bool SaveSystem::deleteSave(uint8_t index)
{
    if (!hasSave(index))
        return false;

    if (index == current_save)
    {
        Debug::log("Cannot delete the active save!");
        return false;
    }

    try
    {
        if (!removeSaveFolder(index))
            return false;

        unregisterSave(index);

        Debug::log(
            "Deleted save ID: ",
            static_cast<int>(index)
        );

        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to delete save: ", e.what());
        return false;
    }
}


// Save renaming
bool SaveSystem::renameSave(
    uint8_t index,
    const std::string& newname)
{
    if (!hasSave(index) ||
        !isValidSaveName(newname))
    {
        return false;
    }

    const auto oldPath = getSavePath(index);
    const auto newPath = savePath / newname;

    if (savefoldernames.at(index) == newname)
        return true;

    if (isSaveNameRegistered(newname) ||
        std::filesystem::exists(newPath))
    {
        return false;
    }

    try
    {
        std::filesystem::rename(oldPath, newPath);

        savefoldernames.at(index) = newname;

        Debug::log(
            "Renamed save ID ",
            static_cast<int>(index),
            ": ",
            newname
        );

        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to rename save: ", e.what());
        return false;
    }
}


// Flag writing to a specific slot
bool SaveSystem::writeFlagsToSlot(uint8_t index)
{
    const auto path = getSavePath(index);

    if (path.empty())
        return false;

    if (!flags.save(path / flagsFile))
    {
        Debug::log(
            "Failed to write flags to save ID: ",
            static_cast<int>(index)
        );

        return false;
    }

    Debug::log(
        "Wrote flags to save ID: ",
        static_cast<int>(index)
    );

    return true;
}


// Flag loading from a specific slot
bool SaveSystem::loadFlagsFromSlot(uint8_t index)
{
    const auto path = getSavePath(index);

    if (path.empty())
        return false;

    if (!flags.load(path / flagsFile))
    {
        Debug::log(
            "Failed to load flags from save ID: ",
            static_cast<int>(index)
        );

        return false;
    }

    Debug::log(
        "Loaded flags from save ID: ",
        static_cast<int>(index)
    );

    return true;
}


// Save data management
bool SaveSystem::saveToSlot(uint8_t index)
{
    const bool slotExisted = hasSave(index);

    if (!slotExisted)
    {
        if (!createSave(index))
            return false;
    }

    if (!writeFlagsToSlot(index))
    {
        if (!slotExisted)
        {
            removeSaveFolder(index);
            unregisterSave(index);
        }

        return false;
    }

    if (!slotExisted && !writeInitFile())
    {
        removeSaveFolder(index);
        unregisterSave(index);

        Debug::log("Failed to register newly created save!");
        return false;
    }

    return true;
}


// Active save selection
bool SaveSystem::selectSave(uint8_t index)
{
    if (!hasSave(index))
        return false;

    if (index == current_save)
        return true;

    const uint8_t previousSave = current_save;

    current_save = index;

    if (!loadFlagsFromSlot(index))
    {
        current_save = previousSave;
        return false;
    }

    Debug::log(
        "Selected save ID: ",
        static_cast<int>(index)
    );

    return true;
}

// Current save loading
bool SaveSystem::loadCurrentSave()
{
    return loadFlagsFromSlot(current_save);
}


// Current save writing
bool SaveSystem::saveCurrentSave()
{
    return writeFlagsToSlot(current_save);
}


// Registry persistence
bool SaveSystem::writeInitFile()
{
    if (!validateSaveRegistry())
    {
        Debug::log("Cannot write init.dat: invalid save registry!");
        return false;
    }

    try
    {
        std::filesystem::create_directories(savePath);

        std::ofstream file(
            savePath / initFile,
            std::ios::trunc
        );

        if (!file)
        {
            Debug::log("Could not open init.dat for writing!");
            return false;
        }

        file << static_cast<int>(current_save) << '\n';

        std::vector<uint8_t> indices;
        indices.reserve(savefoldernames.size());

        for (const auto& [index, name] : savefoldernames)
            indices.push_back(index);

        std::sort(indices.begin(), indices.end());

        for (const uint8_t index : indices)
        {
            file << static_cast<int>(index)
                 << ' '
                 << savefoldernames.at(index)
                 << '\n';

            if (!file)
            {
                Debug::log("Failed while writing init.dat!");
                return false;
            }
        }

        file.close();

        if (!file)
        {
            Debug::log("Failed to finish writing init.dat!");
            return false;
        }

        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to write init.dat: ", e.what());
        return false;
    }
}


// Save information
uint8_t SaveSystem::getSaveCount() const
{
    return static_cast<uint8_t>(savefoldernames.size());
}


uint8_t SaveSystem::getCurrentSave() const
{
    return current_save;
}


bool SaveSystem::hasSave(uint8_t index) const
{
    return savefoldernames.find(index) != savefoldernames.end();
}


std::string SaveSystem::getSaveName(uint8_t index) const
{
    const auto it = savefoldernames.find(index);

    if (it == savefoldernames.end())
        return {};

    return it->second;
}


const std::unordered_map<uint8_t, std::string>&
SaveSystem::getSaveFolderNames() const
{
    return savefoldernames;
}


// Flag access
Flag SaveSystem::getFlag(const FlagID& id) const
{
    return flags.getFlag(id);
}


void SaveSystem::setFlag(const FlagID& id, Flag value)
{
    flags.setFlag(id, value);
}


// Default template creation
bool SaveSystem::createDefault()
{
    try
    {
        std::filesystem::create_directories(defaultPath);

        return flags.createDefault(defaultPath / flagsFile);
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to create Default template: ", e.what());
        return false;
    }
}
