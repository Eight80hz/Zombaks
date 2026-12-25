#ifndef PISTOL_HPP_INCLUDED
#define PISTOL_HPP_INCLUDED

#include "WeaponStatics.hpp"

class Pistol : public WeaponStatics<Pistol>
{
public:
    Pistol();

    bool fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos = nullptr) override;

    static void init();
};

#endif // PISTOL_HPP_INCLUDED
