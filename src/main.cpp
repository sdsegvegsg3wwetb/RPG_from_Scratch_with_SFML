#include "Game.hpp"
#include "Debug.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    bool debugMode = false;
    bool createDefault = false;

    for (int i = 1; i < argc; ++i)
    {
        std::string_view arg = argv[i];

        if (arg == "--debug")
        {
            debugMode = true;
        }
        else if (arg == "--create_default")
        {
            createDefault = true;
        }
    }

    Debug::Enabled = debugMode;
    Create_Default::Enabled = createDefault;

    if (createDefault)
        std::cout << "requesting Default creation\n";
    if (debugMode)
        std::cout << "Debug mode enabled\n";

    Game game;
    game.init();
    game.run();

    /*try
    {

        game.init();
        game.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << '\n';

        try
        {
            if (game.saves.saveCurrentSave())
            {
                std::cerr << "Emergency save completed.\n";
            }
            else 
            {
                std::cerr << "Emergency save failed";
            }
        }
        catch (const std::exception& saveError)
        {
            std::cerr << "Emergency save failed: "
                    << saveError.what() << '\n';
        }

        return EXIT_FAILURE;
    }
    */
    return 0;
}