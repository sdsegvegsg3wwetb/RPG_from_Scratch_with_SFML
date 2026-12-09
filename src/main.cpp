#include "Game.hpp"
#include "Debug.h"
#include <iostream>
#include <string>
#include <string_view>

int main(int argc, char* argv[])
{

    for (int i = 1; i < argc; ++i)
    {
        std::string_view arg = argv[i];

        if (arg == "--debug")
        {
            Debug::Enabled = true;
        }
        else if (arg == "--create_default")
        {
            Create_Default::Enabled = true;
        }
    }


    if (Create_Default::Enabled)
        std::cout << "requesting Default creation\n";
    if (Debug::Enabled)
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