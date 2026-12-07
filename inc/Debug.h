#pragma once
#include <iostream>

namespace Debug
{
    inline bool Enabled = false;

    template<typename... Args>
    void log(Args&&... args)
    {
        if (!Enabled)
            return;

        (std::cout << ... << args) << '\n';
    }
}


#define DEBUG_LOG(...) \
    do { if (Debug::Enabled) Debug::log(__VA_ARGS__); } while (false)

namespace Create_Default
{
    inline bool Enabled = false;
}

namespace RequestClosing
{
    inline bool Request = false;
}