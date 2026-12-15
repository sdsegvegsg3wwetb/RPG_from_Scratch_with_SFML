
#pragma once

#include <cstdint>
#include <string>
#include <filesystem>
#include <unordered_map>

#include "Flags.hpp"

static constexpr uint8_t MAX_SAVE_COUNT = 255;

class SaveSystem
{
private:
    // Paths
    const std::filesystem::path savePath = "../assets/saves";
    const std::filesystem::path defaultPath = "../assets/saves/Default";

    const std::filesystem::path initFile = "init.dat";
    const std::filesystem::path flagsFile = "flags.dat";

    // Active save
    uint8_t current_save = 0;

    // Registered saves: ID -> folder name
    std::unordered_map<uint8_t, std::string> savefoldernames;

    // Currently loaded game data
    Flags flags;

    // Initialization helpers
    bool createDefault();
    bool loadSaveRegistry();
    bool validateSaveRegistry() const;

    // Path and name helpers
    std::filesystem::path getSavePath(uint8_t index) const;
    bool isValidSaveName(const std::string& name) const;
    bool isSaveNameRegistered(const std::string& name) const;
    std::string generateSaveName(uint8_t index) const;

    // Registry helpers
    bool registerSave(uint8_t index, const std::string& name);
    void unregisterSave(uint8_t index);

    // File operations
    bool createSaveFolder(const std::string& name);
    bool removeSaveFolder(uint8_t index);
    bool writeFlagsToSlot(uint8_t index);
    bool loadFlagsFromSlot(uint8_t index);

public:
    // Initialization
    bool init();

    // Save registry management
    bool createSave(uint8_t index, const std::string& name = "");
    bool deleteSave(uint8_t index);
    bool renameSave(uint8_t index, const std::string& newname);

    // Active save management
    bool selectSave(uint8_t index);

    // Save data management
    bool saveToSlot(uint8_t index);
    bool saveCurrentSave();
    bool loadCurrentSave();

    // Registry persistence
    bool writeInitFile();

    // Save information
    uint8_t getSaveCount() const;
    uint8_t getCurrentSave() const;
    bool hasSave(uint8_t index) const;
    std::string getSaveName(uint8_t index) const;

    const std::unordered_map<uint8_t, std::string>&
        getSaveFolderNames() const;

    // Flag access
    Flag getFlag(const FlagID& id) const;
    void setFlag(const FlagID& id, Flag value);
};
