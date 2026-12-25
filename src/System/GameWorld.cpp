#include "System/GameWorld.hpp"

#include <iostream>
#include "System/GraphicsUtils.hpp"
#include "Hunter.hpp"
#include "Bot.hpp"
#include "Zombie.hpp"
#include "Props/Props.hpp"
#include "Weapons/Weapons.hpp"

GameWorld::GameWorld() :
    _dt(DT),
    _level(MAP_SIZE, MAP_SIZE),
    _killCount(0),
    _phyManager(_dt, CELL_SIZE, Vec2(MAP_SIZE, MAP_SIZE), this)
{
    _phyManager.setGravity(Vec2(0.0f, 0.0f));
    _phyManager.setPrecision(2);

    Guts::init();
    Zombie::registerObject(this);
    Hunter::registerObject(this);
    Bot::registerObject(this);
}

void GameWorld::initializeWeapons()
{
    SoundPlayer::initSynthesizedSFX();
    Bullet::init();
    BulletShell::init();
    AK::init();
    Shotgun::init();
    Pistol::init();
    Smoke::init();
    Fire::init();
    Explosion::init();
}

void GameWorld::initEventHandler(sf::RenderWindow& window)
{
    _eventManager.init(&window);
}

void GameWorld::addEntity(WorldEntity* entity)
{
    _entities.push_back(entity);
    entity->initPhysics(this);
}

void GameWorld::update()
{
    _cleanEntities();

    _phyManager.update();

    for (WorldEntity* entity : _entities)
    {
        if (!entity->isDying())
        {
            entity->update(*this);
        }
    }
}

void GameWorld::_cleanEntities()
{
    for (auto it = _entities.begin(); it != _entities.end(); )
    {
        WorldEntity* entity = *it;
        if (entity->isDying())
        {
            it = _entities.erase(it);
            entity->kill(this);
        }
        else
        {
            if (entity->isDone())
            {
                entity->setDying();
            }
            ++it;
        }
    }
}

void GameWorld::clear()
{
    for (WorldEntity* entity : _entities)
    {
        entity->kill(this);
    }
    _entities.clear();
    _phyManager.clear();

    Hunter::clear();
    Bot::clear();
    Zombie::clear();
    Bullet::clear();
    BulletShell::clear();
    Smoke::clear();
    Fire::clear();
    Explosion::clear();
    Guts::clear();

    SoundPlayer::stopAll();
    GameRender::resetScene();
    _killCount = 0;
}

GridCell* GameWorld::getBodiesAt(const Vec2& coord)
{
    return _phyManager.getBodyAt(coord);
}

void GameWorld::render()
{
    for (WorldEntity* entity : _entities)
    {
        entity->render();
    }
}

void GameWorld::removeBody(BodyID id)
{
    _phyManager.killBody(id);
}

U_2DConstraint* GameWorld::addConstraint(BodyID body1, BodyID body2, float length)
{
    return _phyManager.addConstraint(body1, body2, length);
}

BodyID GameWorld::addBody()
{
    return _phyManager.addBody(Vec2(0, 0));
}

void GameWorld::removeConstraint(U_2DConstraint* constraint)
{
    _phyManager.killConstraint(constraint);
}

U_2DBody* GameWorld::getBodyByID(BodyID id)
{
    return U_2DCollisionManager::getBodyByID(id);
}

uint32_t GameWorld::registerEntityClass(AccessFunc func)
{
    m_accessFuncs.push_back(func);
    return static_cast<uint32_t>(m_accessFuncs.size());
}

WorldEntity* GameWorld::getEntityByID(EntityID id)
{
    if (id == ENTITY_NULL)
        return nullptr;

    uint32_t classID  = static_cast<uint32_t>(id >> 32);
    if (classID == 0 || classID > m_accessFuncs.size())
        return nullptr;

    uint32_t entityID = static_cast<uint32_t>(id);
    return m_accessFuncs[classID - 1](entityID);
}
