#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <filesystem>

#include "Flags.hpp"

static constexpr uint8_t MAX_SAVE_COUNT = 255;

class SaveSystem
{
public:
    bool init();

    // Save management
    bool createSave(const std::string& name);
    bool deleteSave(uint8_t index);
    bool renameSave(uint8_t index, const std::string& name);
    bool selectSave(uint8_t index);

    uint8_t getSaveCount() const;
    uint8_t getCurrentSave() const;

    const std::vector<std::string>& getSaveFolderNames() const;

    // Flag management
    Flag getFlag(const FlagID& id) const;
    void setFlag(const FlagID& id, Flag value);

    // Persistence
    bool loadCurrentSave();
    bool saveCurrentSave();
    bool writeInitFile();

private:
    const std::filesystem::path savePath = "../assets/saves";
    const std::filesystem::path defaultPath = "../assets/saves/Default";

    const std::filesystem::path initFile = "init.dat";
    const std::filesystem::path flagsFile = "flags.dat";

    uint8_t current_save = 0;
    std::vector<std::string> savefoldernames;

    Flags flags;

    bool createDefault();

    bool isValidSaveName(const std::string& name) const;
    std::filesystem::path getSavePath(uint8_t index) const;
};