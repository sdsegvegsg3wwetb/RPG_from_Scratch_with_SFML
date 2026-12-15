#pragma once
#include "FourCycleAnimation.hpp"

class Water : public FourCycleAnimation
{
public:
  Water()
    : FourCycleAnimation(TextureID::WaterAnimation)
    {

    }
};