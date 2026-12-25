#ifndef SHOTGUN_HPP_INCLUDED
#define SHOTGUN_HPP_INCLUDED

#include "WeaponStatics.hpp"

class Shotgun : public WeaponStatics<Shotgun>
{
public:
    Shotgun();

    bool fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos = nullptr) override;

    static void init();
};

#endif // SHOTGUN_HPP_INCLUDED
