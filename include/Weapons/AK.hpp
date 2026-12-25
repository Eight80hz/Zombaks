#ifndef AK_HPP_INCLUDED
#define AK_HPP_INCLUDED

#include "WeaponStatics.hpp"

class AK : public WeaponStatics<AK>
{
public:
    AK();

    bool fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos = nullptr) override;

    static void init();

private:
    static std::vector<size_t> m_shootSounds;
};

#endif // AK_HPP_INCLUDED
