#include "Game.hpp"
#include "RoomScene.hpp"
#include "StartScene.hpp"
#include "RenderSettings.hpp"

Game::Game()
    : gameView(sf::FloatRect({0.f, 0.f}, RenderSettings::View)),
      windowView(sf::FloatRect({0.f, 0.f}, RenderSettings::View)),
      window(sf::VideoMode({800u, 600u}), "My Game"),
      input(window, windowView),
      scenes(gamecontext,prerendercontext)
{
    window.setView(windowView);

    const sf::Vector2u renderSize = static_cast<sf::Vector2u>(sf::Vector2f{
        RenderSettings::View.x,
        RenderSettings::View.y}
    );

    if (!rendertexture.resize(renderSize))
        throw std::runtime_error("Failed to create render texture");

    rendertexture.setView(gameView);
    window.setFramerateLimit(60);
}

void Game::init()
{
    sf::Clock clock;
    //Registration and gamecontextinit
    to_main::RegistryResources();
    sounds.init();
    if (!saves.init())
    {
        throw std::runtime_error("Failed SaveSystem::init");
    }
    overlay.initialize(gamecontext);
    //create ruleset
    OverlayRuleset gameplayRules;
    //OverlayRule{TYPE: OverlayType::Pause, CONSTRUCTED: true, ALLOWED: true}
    gameplayRules.add(OverlayType::Pause, true, true);
    gameplayRules.add(OverlayType::Inventory, false, false);
    gameplayRules.add(OverlayType::Map, false, false);
    gameplayRules.add(OverlayType::Dialog, false, false);
    gameplayRules.add(OverlayType::Particle, false, false);

    overlay.applyRuleset(gameplayRules);
    //Testing
    scenes.init();
    scenes.requestSceneChange(SceneID::StartScene);

    std::cout << "Game init took " << clock.getElapsedTime().asMicroseconds() << " us\n";
}

void Game::run()
{
    while (window.isOpen())
    {
        processEvents();
        update();
        render();
        if (RequestClosing::Request)
        {
            window.close();
        }
    }
}

void Game::processEvents()
{
    while (const auto event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }
        else if (event->is<sf::Event::Resized>())
        {
            updateViewport();
        }
    }
}

void Game::update()
{
    input.update();

    if (input.wasPressed(InputAction::Pause))
    {
        overlay.toggle(OverlayType::Pause);
    }

    if (overlay.isActive(OverlayType::Pause))
    {
        return;
    }

    gameTick++;
    scenes.update();
    overlay.update();
}

void Game::render()
{
    window.clear(sf::Color::Black);
    rendertexture.clear(sf::Color::Black);

    scenes.draw();
    rendertexture.display();

    window.setView(windowView);

    sf::Sprite sprite{rendertexture.getTexture()};
    window.draw(sprite);

    overlay.draw(postrendercontext);

    window.display();
}

void Game::updateViewport()
{
    const sf::Vector2u windowSize = window.getSize();

    if (windowSize.x == 0 || windowSize.y == 0)
        return;

    constexpr float gameWidth = 800.f;
    constexpr float gameHeight = 600.f;

    const float windowRatio =
        static_cast<float>(windowSize.x) / windowSize.y;

    const float gameRatio = gameWidth / gameHeight;

    sf::FloatRect viewport;

    if (windowRatio > gameRatio)
    {
        const float width = gameRatio / windowRatio;

        viewport = sf::FloatRect(
            {(1.f - width) / 2.f, 0.f},
            {width, 1.f}
        );
    }
    else
    {
        const float height = windowRatio / gameRatio;

        viewport = sf::FloatRect(
            {0.f, (1.f - height) / 2.f},
            {1.f, height}
        );
    }

    windowView.setViewport(viewport);
}