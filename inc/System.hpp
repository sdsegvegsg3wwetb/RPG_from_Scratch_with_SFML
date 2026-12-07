#pragma once

class System
{
protected:
    System() = default;
    ~System() = default;

public:
    System(const System&) = delete;
    System& operator=(const System&) = delete;

    System(System&&) = delete;
    System& operator=(System&&) = delete;
};