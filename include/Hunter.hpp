#ifndef HUNTER_HPP_INCLUDED
#define HUNTER_HPP_INCLUDED

#include "HunterBase.hpp"
#include "System/WorldEntityPool.hpp"
#include "System/EventManager.hpp"

class Hunter : public HunterBase, public WorldEntityPool<Hunter>
{
public:
    Hunter();
    Hunter(float x, float y);

    void updateControls(EventManager& em, GameWorld& world);
    void update(GameWorld& world) override;
    void kill(GameWorld* world) override;

    static void initialize();

private:
    Vec2  _vel;
    bool  _isMoving;
    bool  _isSprinting;
};

#endif // HUNTER_HPP_INCLUDED
