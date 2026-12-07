#include "FourCycleAnimation.hpp"

class WaterTile : public FourCycleAnimation
{
public:
    WaterTile()
      :FourCycleAnimation(TextureID::WaterAnimation)
    {

    }
};