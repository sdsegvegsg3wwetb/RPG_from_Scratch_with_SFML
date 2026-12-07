#include "SaveSystem.hpp"
#include "Debug.h"

#include <fstream>
#include <algorithm>
#include <utility>

bool SaveSystem::isValidSaveName(const std::string& name) const
{
    if (name.empty() || name == "." || name == ".." || name == "Default")
        return false;

    if (name.find('/') != std::string::npos ||
        name.find('\\') != std::string::npos ||
        name.find('\n') != std::string::npos ||
        name.find('\r') != std::string::npos)
        return false;

    return true;
}

std::filesystem::path SaveSystem::getSavePath(uint8_t index) const
{
    return savePath / savefoldernames.at(index);
}

bool SaveSystem::writeInitFile()
{
    std::ofstream file(
        savePath / initFile,
        std::ios::binary | std::ios::trunc
    );

    if (!file)
    {
        Debug::log("Could not open init.dat for writing!");
        return false;
    }

    // Write current save index as one binary byte.
    file.write(
        reinterpret_cast<const char*>(&current_save),
        sizeof(current_save)
    );

    if (!file)
        return false;

    // Write each save folder name as a text line.
    for (const std::string& name : savefoldernames)
    {
        file << name << '\n';

        if (!file)
            return false;
    }

    return file.good();
}

bool SaveSystem::init()
{
    Debug::log("Initializing SaveSystem...");

    try
    {
        // This flag only creates the Default template.
        // It does not create init.dat or register a save.
        if (Create_Default::Enabled)
        {
            Debug::log("Requesting Default creation...");

            if (!createDefault())
            {
                Debug::log("Failed to create Default template!");
                return false;
            }
        }

        // init.dat must already exist.
        const std::filesystem::path initPath = savePath / initFile;

        Debug::log("Reading init file: ",
            std::filesystem::absolute(initPath).string());

        std::ifstream file(initPath, std::ios::binary);

        if (!file)
        {
            Debug::log("Could not open init.dat!");
            return false;
        }

        // Read the current save index.
        uint8_t loadedCurrentSave = 0;

        file.read(
            reinterpret_cast<char*>(&loadedCurrentSave),
            sizeof(loadedCurrentSave)
        );

        if (!file)
        {
            Debug::log("Could not read current save index!");
            return false;
        }

        // Read the registered save folder names.
        std::vector<std::string> loadedNames;
        std::string name;

        while (std::getline(file, name))
        {
            if (name.empty())
            {
                Debug::log("Found an empty save folder name!");
                return false;
            }

            loadedNames.push_back(name);
        }

        if (file.bad())
        {
            Debug::log("Error while reading init.dat!");
            return false;
        }

        // Validate registry contents.
        if (loadedNames.empty() ||
            loadedNames.size() > MAX_SAVE_COUNT ||
            loadedCurrentSave >= loadedNames.size())
        {
            Debug::log("Invalid save registry data!");
            return false;
        }

        for (size_t i = 0; i < loadedNames.size(); ++i)
        {
            const std::string& saveName = loadedNames[i];

            if (!isValidSaveName(saveName))
            {
                Debug::log("Invalid save name: ", saveName);
                return false;
            }

            // Reject duplicate folder names.
            if (std::find(
                    loadedNames.begin(),
                    loadedNames.begin() + i,
                    saveName
                ) != loadedNames.begin() + i)
            {
                Debug::log("Duplicate save name: ", saveName);
                return false;
            }

            const std::filesystem::path folderPath = savePath / saveName;

            if (!std::filesystem::is_directory(folderPath))
            {
                Debug::log("Save folder does not exist: ", saveName);
                return false;
            }

            if (!std::filesystem::is_regular_file(folderPath / flagsFile))
            {
                Debug::log("Missing flags.dat in save: ", saveName);
                return false;
            }
        }

        // Only update the object's state after the registry is validated.
        current_save = loadedCurrentSave;
        savefoldernames = std::move(loadedNames);

        Debug::log("Save registry loaded successfully!");
        Debug::log("Registered saves: ", savefoldernames.size());
        Debug::log("Current save index: ",
            static_cast<int>(current_save));
        Debug::log("Current save folder: ",
            savefoldernames[current_save]);

        Debug::log("SaveSystem initialized successfully!");
        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Filesystem error: ", e.what());
        return false;
    }
}

bool SaveSystem::createSave(const std::string& name)
{
    if (savefoldernames.size() >= MAX_SAVE_COUNT ||
        !isValidSaveName(name))
        return false;

    const std::filesystem::path destination = savePath / name;

    if (std::filesystem::exists(destination))
        return false;

    try
    {
        if (!std::filesystem::is_directory(defaultPath) ||
            !std::filesystem::exists(defaultPath / flagsFile))
            return false;

        std::filesystem::copy(
            defaultPath,
            destination,
            std::filesystem::copy_options::recursive
        );

        savefoldernames.push_back(name);

        if (!writeInitFile())
        {
            savefoldernames.pop_back();
            std::filesystem::remove_all(destination);
            return false;
        }

        Debug::log("Created save: ", name);
        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to create save: ", e.what());
        return false;
    }
}

bool SaveSystem::deleteSave(uint8_t index)
{
    if (index >= savefoldernames.size() ||
        index == current_save)
        return false;

    try
    {
        const std::filesystem::path path = getSavePath(index);
        const std::string oldName = savefoldernames[index];
        const uint8_t previousCurrentSave = current_save;

        if (!std::filesystem::remove_all(path))
            return false;

        savefoldernames.erase(savefoldernames.begin() + index);

        if (current_save > index)
            --current_save;

        if (!writeInitFile())
        {
            savefoldernames.insert(
                savefoldernames.begin() + index,
                oldName
            );

            current_save = previousCurrentSave;
            return false;
        }

        Debug::log("Deleted save: ", oldName);
        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to delete save: ", e.what());
        return false;
    }
}

bool SaveSystem::renameSave(uint8_t index, const std::string& name)
{
    if (index >= savefoldernames.size() ||
        !isValidSaveName(name))
        return false;

    const std::filesystem::path oldPath = getSavePath(index);
    const std::filesystem::path newPath = savePath / name;

    if (oldPath == newPath)
        return true;

    if (std::filesystem::exists(newPath))
        return false;

    try
    {
        std::filesystem::rename(oldPath, newPath);

        const std::string oldName = savefoldernames[index];
        savefoldernames[index] = name;

        if (!writeInitFile())
        {
            savefoldernames[index] = oldName;
            std::filesystem::rename(newPath, oldPath);
            return false;
        }

        Debug::log("Renamed save: ", oldName, " -> ", name);
        return true;
    }
    catch (const std::filesystem::filesystem_error& e)
    {
        Debug::log("Failed to rename save: ", e.what());
        return false;
    }
}

bool SaveSystem::selectSave(uint8_t index)
{
    if (index >= savefoldernames.size())
        return false;

    const uint8_t previous = current_save;
    current_save = index;

    if (!loadCurrentSave())
    {
        current_save = previous;
        return false;
    }

    if (!writeInitFile())
    {
        current_save = previous;
        loadCurrentSave();
        return false;
    }

    Debug::log("Selected save: ", savefoldernames[current_save]);
    return true;
}

uint8_t SaveSystem::getSaveCount() const
{
    return static_cast<uint8_t>(savefoldernames.size());
}

uint8_t SaveSystem::getCurrentSave() const
{
    return current_save;
}

const std::vector<std::string>& SaveSystem::getSaveFolderNames() const
{
    return savefoldernames;
}

bool SaveSystem::loadCurrentSave()
{
    if (current_save >= savefoldernames.size())
        return false;

    return flags.load(getSavePath(current_save) / flagsFile);
}

bool SaveSystem::saveCurrentSave()
{
    if (current_save >= savefoldernames.size())
        return false;

    return flags.save(getSavePath(current_save) / flagsFile);
}

Flag SaveSystem::getFlag(const FlagID& id) const
{
    return flags.getFlag(id);
}

void SaveSystem::setFlag(const FlagID& id, Flag value)
{
    flags.setFlag(id, value);
}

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