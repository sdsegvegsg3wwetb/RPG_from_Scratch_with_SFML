#pragma once
#include "Scene.hpp"
#include "Utility.hpp"
#include <SFML/Graphics.hpp>
#include "Context.hpp"
#include "ResourceSingletons.hpp"
#include "RenderSettings.hpp"
#include "Debug.h"
#include <cstdlib>

class StartScene : public Scene
{
private:
    sf::Font font;

    TextField continuebutton;
    TextField loadsavesbutton;
    TextField settingsbutton;
    TextField closebutton;

    std::shared_ptr<sf::Texture> background_texture;
    sf::RectangleShape background;

    SoundPlayer::LoadedSound button_sound;
    SoundPlayer::LoadedSound background_sound;

public:
    StartScene(GameContext& gamecontext, RenderContext& rendercontext)
      : Scene(gamecontext, rendercontext),
        button_sound(context.sound,SoundID::Button),
        background_sound(context.sound,SoundID::StartRoom),
        font("../assets/fonts/calibri.ttf"),
        loadsavesbutton(TextureID::NineSliceButton, font),
        settingsbutton(TextureID::NineSliceButton, font),
        closebutton(TextureID::NineSliceButton, font),
        continuebutton(TextureID::NineSliceButton, font),
        background_texture(TextureManager::getInstance().get(TextureID::Background))
    {
        background.setTexture(background_texture.get());

        sf::Vector2f size{600.f,30.f};
        TextField::AlignmentMode alignment = TextField::AlignmentMode::middle;

        background.setSize(RenderSettings::View);
        background.setPosition({0.f,0.f});
        continuebutton.setPosition({100.f,300.f});
        continuebutton.setSize({size});
        continuebutton.setAlignment(alignment);
        continuebutton.setString("Continue");
        continuebutton.setFillColor(sf::Color::Black);
        loadsavesbutton.setPosition({100.f,350.f});
        loadsavesbutton.setSize({size});
        loadsavesbutton.setAlignment(alignment);
        loadsavesbutton.setString("Load saves");
        loadsavesbutton.setFillColor(sf::Color::Black);
        settingsbutton.setPosition({100.f,400.f});
        settingsbutton.setSize({size});
        settingsbutton.setAlignment(alignment);
        settingsbutton.setString("Settings");
        settingsbutton.setFillColor(sf::Color::Black);
        closebutton.setPosition({100.f,450.f});
        closebutton.setSize({size});
        closebutton.setAlignment(alignment);
        closebutton.setString("Close");
        closebutton.setFillColor(sf::Color::Black);

        background_sound.play();
    }

    void update() override
    {
        auto mouse_pos = context.input.getMousePos();
        auto confirm = context.input.wasPressed(InputAction::LeftClick);
        if (closebutton.contains(mouse_pos) && confirm)
        {
            button_sound.play();
            Debug::log("[StartScene::update] Close Button Pressed");
            RequestClosing::Request = true;
        }
        else if (loadsavesbutton.contains(mouse_pos) && confirm)
        {
            button_sound.play();
            context.events.publish(SceneSwitchRequest{SceneID::SaveSelectorScene});
        }
        else if (settingsbutton.contains(mouse_pos) && confirm)
        {
            button_sound.play();
            //settingsscene
        }
        else if (continuebutton.contains(mouse_pos) && confirm)
        {
            button_sound.play();
            context.saves.loadCurrentSave();
            context.events.publish(SceneSwitchRequest{SceneID::RoomScene});
        }
    }
    void draw() override
    {
        rcontext.target.draw(background);
        continuebutton.draw(rcontext.target);
        loadsavesbutton.draw(rcontext.target);
        settingsbutton.draw(rcontext.target);
        closebutton.draw(rcontext.target);
    }
};