#ifndef BOT_HPP_INCLUDED
#define BOT_HPP_INCLUDED

#include "HunterBase.hpp"

class Bot : public HunterBase, public WorldEntityPool<Bot>
{
public:
    Bot();
    Bot(float x, float y, int weaponIndex = 0);

    void hit(WorldEntity* entity, GameWorld* gameWorld) override;
    void setTarget(WorldEntity* entity) { m_target = entity; }
    void update(GameWorld& world) override;
    void kill(GameWorld* world) override;

    static void initialize();

private:
    WorldEntity* m_target;
    size_t m_getTargetCount;
    float  m_retargetTimer;
    float  m_formationAngle;

    void computeControls(GameWorld& world);
    void getTarget(GameWorld* world);
};

#endif // BOT_HPP_INCLUDED
