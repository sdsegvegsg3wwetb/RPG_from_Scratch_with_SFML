#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

class ShadarManager
{
private:
    std::vector<sf::Shader> shadar;
public:
    void init();
    void update(sf::RenderTexture& texture);
};