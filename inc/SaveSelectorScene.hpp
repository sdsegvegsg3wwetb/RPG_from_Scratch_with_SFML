#pragma once

#include "Scene.hpp"

#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>

#include "Utility.hpp"
#include "ResourceSingletons.hpp"
#include "RenderSettings.hpp"

class SaveSelectorScene : public Scene
{
private:
    enum class SelectorMode
    {
        BrowsingSlots,
        BrowsingActions
    };

    enum class SaveAction
    {
        Load,
        Save,
        Rename,
        Delete,
        Create
    };

    static constexpr std::size_t SLOT_COUNT = 255;
    static constexpr std::size_t VISIBLE_SLOTS = 7;

    static constexpr float SCREEN_WIDTH = 800.f;

    static constexpr float SLOT_X = 100.f;
    static constexpr float SLOT_Y = 25.f;
    static constexpr float SLOT_WIDTH = 600.f;
    static constexpr float SLOT_HEIGHT = 46.f;
    static constexpr float SLOT_SPACING = 8.f;

    static constexpr float ACTION_WIDTH = 150.f;
    static constexpr float ACTION_HEIGHT = 55.f;
    static constexpr float ACTION_SPACING = 12.f;
    static constexpr float ACTION_Y = 490.f;

    sf::Font font;

    std::vector<TextField> slots;
    std::vector<TextField> menuEntries;
    std::vector<SaveAction> menuActions;

    SelectorMode mode = SelectorMode::BrowsingSlots;

    std::size_t current_active = 0;
    std::size_t current_menu_action = 0;

    std::shared_ptr<sf::Texture> background_texture;
    sf::RectangleShape background;

    // Creates a slot entry.
    TextField createEntry(const std::string& label)
    {
        TextField field(TextureID::NineSliceButton, font);

        field.setSize({ SLOT_WIDTH, SLOT_HEIGHT });
        field.setAlignment(TextField::AlignmentMode::middle);
        field.setCharacterSize(22);
        field.setPadding({ 12.f, 0.f });
        field.setString(label);
        field.setPreset(TextField::Preset::Retro);

        return field;
    }

    // Creates an action entry.
    TextField createActionEntry(const std::string& label)
    {
        TextField field(TextureID::NineSliceButton, font);

        field.setSize({ ACTION_WIDTH, ACTION_HEIGHT });
        field.setAlignment(TextField::AlignmentMode::middle);
        field.setCharacterSize(20);
        field.setString(label);
        field.setPreset(TextField::Preset::Retro);

        return field;
    }

    // Rebuilds the slot list.
    void refreshSaves()
    {
        slots.clear();
        slots.reserve(SLOT_COUNT);

        for (std::size_t i = 0; i < SLOT_COUNT; ++i)
        {
            const auto id = static_cast<std::uint8_t>(i);

            std::string label = "Slot " + std::to_string(i) + " - ";

            if (context.saves.hasSave(id))
            {
                label += context.saves.getSaveName(id);

                if (id == context.saves.getCurrentSave())
                    label += "  [ACTIVE]";
            }
            else
            {
                label += "Empty";
            }

            slots.push_back(createEntry(label));
        }

        if (current_active >= SLOT_COUNT)
            current_active = SLOT_COUNT - 1;

        refreshActions();
        updateSelection();
    }

    // Rebuilds the available actions.
    void refreshActions()
    {
        menuEntries.clear();
        menuActions.clear();

        current_menu_action = 0;

        const auto id = static_cast<std::uint8_t>(current_active);

        const bool slotOccupied = context.saves.hasSave(id);
        const bool activeSlot = id == context.saves.getCurrentSave();

        if (activeSlot)
        {
            menuActions.push_back(SaveAction::Save);
            menuEntries.push_back(createActionEntry("Save"));
        }

        if (slotOccupied)
        {
            menuActions.push_back(SaveAction::Load);
            menuEntries.push_back(createActionEntry("Load"));

            menuActions.push_back(SaveAction::Rename);
            menuEntries.push_back(createActionEntry("Rename"));
        }

        if (!activeSlot)
        {
            menuActions.push_back(SaveAction::Save);
            menuEntries.push_back(createActionEntry("Save"));
        }

        if (!slotOccupied)
        {
            menuActions.push_back(SaveAction::Create);
            menuEntries.push_back(createActionEntry("Create"));
        }
        else if (!activeSlot)
        {
            menuActions.push_back(SaveAction::Delete);
            menuEntries.push_back(createActionEntry("Delete"));
        }

        updateSelection();
    }

    // Updates selection visuals.
    void updateSelection()
    {
        for (std::size_t i = 0; i < slots.size(); ++i)
        {
            slots[i].setVisualState(
                i == current_active
                    ? TextField::VisualState::Selected
                    : TextField::VisualState::Normal
            );
        }

        for (std::size_t i = 0; i < menuEntries.size(); ++i)
        {
            menuEntries[i].setVisualState(
                mode == SelectorMode::BrowsingActions &&
                i == current_menu_action
                    ? TextField::VisualState::Selected
                    : TextField::VisualState::Normal
            );
        }
    }

    // Moves the highlighted slot.
    void moveSlot(int direction)
    {
        if (direction < 0 && current_active > 0)
            --current_active;
        else if (direction > 0 && current_active + 1 < SLOT_COUNT)
            ++current_active;
        else
            return;

        refreshActions();
        updateSelection();
    }

    // Moves through the action menu.
    void moveAction(int direction)
    {
        if (menuActions.empty())
            return;

        if (direction < 0)
        {
            if (current_menu_action == 0)
            {
                mode = SelectorMode::BrowsingSlots;
                updateSelection();
                return;
            }

            --current_menu_action;
        }
        else if (direction > 0)
        {
            if (current_menu_action + 1 < menuActions.size())
                ++current_menu_action;
        }

        updateSelection();
    }

    // Loads the highlighted save.
    void loadSelectedSave()
    {
        const auto id = static_cast<std::uint8_t>(current_active);

        if (!context.saves.selectSave(id))
            return;

        if (!context.saves.writeInitFile())
            return;

        context.events.publish(
            SceneSwitchRequest{ SceneID::RoomScene }
        );
    }

    // Saves current memory into the highlighted slot.
    void saveSelectedSave()
    {
        const auto id = static_cast<std::uint8_t>(current_active);

        if (!context.saves.saveToSlot(id))
            return;

        mode = SelectorMode::BrowsingSlots;

        refreshSaves();
    }

    // Renames the highlighted save.
    void renameSelectedSave()
    {
        // TODO: Implement renaming later.
    }

    // Deletes the highlighted save.
    void deleteSelectedSave()
    {
        const auto id = static_cast<std::uint8_t>(current_active);

        if (!context.saves.hasSave(id))
            return;

        if (id == context.saves.getCurrentSave())
            return;

        if (!context.saves.deleteSave(id))
            return;

        if (!context.saves.writeInitFile())
            return;

        mode = SelectorMode::BrowsingSlots;

        refreshSaves();
    }

    // Creates an empty save from the Default template.
    void createSelectedSave()
    {
        const auto id = static_cast<std::uint8_t>(current_active);

        if (!context.saves.createSave(id))
            return;

        if (!context.saves.writeInitFile())
            return;

        mode = SelectorMode::BrowsingSlots;

        refreshSaves();
    }

    // Executes the highlighted action.
    void executeSelectedAction()
    {
        if (current_menu_action >= menuActions.size())
            return;

        switch (menuActions[current_menu_action])
        {
        case SaveAction::Load:
            loadSelectedSave();
            break;

        case SaveAction::Save:
            saveSelectedSave();
            break;

        case SaveAction::Rename:
            renameSelectedSave();
            break;

        case SaveAction::Delete:
            deleteSelectedSave();
            break;

        case SaveAction::Create:
            createSelectedSave();
            break;
        }
    }

    // Handles player input.
    void handleInput()
    {
        const bool up =
            context.input.wasPressed(InputAction::Up);

        const bool down =
            context.input.wasPressed(InputAction::Down);

        const bool left =
            context.input.wasPressed(InputAction::Left);

        const bool right =
            context.input.wasPressed(InputAction::Right);

        const bool confirm =
            context.input.wasPressed(InputAction::Event);

        if (mode == SelectorMode::BrowsingSlots)
        {
            if (left)
            {
                context.events.publish(
                    SceneSwitchRequest{ SceneID::StartScene }
                );

                return;
            }

            if (up)
                moveSlot(-1);

            if (down)
                moveSlot(1);

            if (confirm)
            {
                mode = SelectorMode::BrowsingActions;
                current_menu_action = 0;
                updateSelection();
            }
        }
        else if (mode == SelectorMode::BrowsingActions)
        {
            if (left)
                moveAction(-1);

            if (right)
                moveAction(1);

            if (confirm)
                executeSelectedAction();
        }
    }

public:

    SaveSelectorScene(
        GameContext& gamecontext,
        RenderContext& rendercontext
    )
        : Scene(gamecontext, rendercontext),
          font("../assets/fonts/calibri.ttf"),
          background_texture(TextureManager::getInstance().get(TextureID::SaveSelectorBackground))
    {
        background.setTexture(background_texture.get());
        const auto size = static_cast<sf::Vector2f>(background_texture->getSize());
        background.setSize(size);
        const sf::Vector2f scale = {
            static_cast<float>(RenderSettings::View.x) / size.x,
            static_cast<float>(RenderSettings::View.y) / size.y
        };
        background.setScale(scale);      
                
        
        current_active =
            std::min<std::size_t>(
                context.saves.getCurrentSave(),
                SLOT_COUNT - 1
            );

        refreshSaves();
    }

    // Updates scene elements and input.
    void update() override
    {
        for (auto& slot : slots)
            slot.update();

        for (auto& entry : menuEntries)
            entry.update();

        handleInput();
    }

    // Draws the visible slots and actions.
    void draw() override
    {
        rcontext.target.draw(background);

        std::size_t firstVisible = 0;

        if (current_active >= VISIBLE_SLOTS)
        {
            firstVisible =
                current_active - VISIBLE_SLOTS + 1;
        }

        for (std::size_t i = 0; i < VISIBLE_SLOTS; ++i)
        {
            const std::size_t slotIndex = firstVisible + i;

            if (slotIndex >= slots.size())
                break;

            const float y =
                SLOT_Y + i * (SLOT_HEIGHT + SLOT_SPACING);

            slots[slotIndex].setPosition({
                SLOT_X,
                y
            });

            slots[slotIndex].draw(
                rcontext.target,
                sf::RenderStates{}
            );
        }

        if (menuEntries.empty())
            return;

        const float totalWidth =
            menuEntries.size() * ACTION_WIDTH +
            (menuEntries.size() - 1) * ACTION_SPACING;

        const float startX =
            (SCREEN_WIDTH - totalWidth) * 0.5f;

        for (std::size_t i = 0; i < menuEntries.size(); ++i)
        {
            const float x =
                startX + i * (ACTION_WIDTH + ACTION_SPACING);

            menuEntries[i].setPosition({
                x,
                ACTION_Y
            });

            menuEntries[i].draw(
                rcontext.target,
                sf::RenderStates{}
            );
        }
    }
};
