#include "Weapons/Bullet.hpp"

#include "System/GameWorld.hpp"
#include "Props/ExplosionProvider.hpp"
#include "System/GameRender.hpp"
#include "Props/Guts.hpp"
#include "Zombie.hpp"
#include <cmath>
#include <algorithm>

size_t Bullet::_textureID = 0;

Bullet::Bullet() :
    StandardEntity(),
    _damage(20.0f),
    _speed(35.0f),
    _recoilForce(0.0f),
    _impact(8.0f),
    _penetration(0),
    _maxDistance(1400.0f),
    _hitCount(0),
    _v(0.0f, 0.0f),
    _distance(0.0f),
    _ownVertexArray(sf::Quads, 4),
    _done(true)
{
}

Bullet::Bullet(float angleOffset, float speed, float damage, int penetration) :
    StandardEntity(0.0f, 0.0f, angleOffset),
    _damage(damage),
    _speed(speed),
    _recoilForce(0.0f),
    _impact(8.0f),
    _penetration(penetration),
    _maxDistance(1400.0f),
    _hitCount(0),
    _v(speed, speed),
    _distance(0.0f),
    _ownVertexArray(sf::Quads, 4),
    _done(false)
{
    _type = EntityTypes::BULLET;
}

Bullet::Bullet(const Bullet& bullet) :
    StandardEntity(bullet.m_coord.x, bullet.m_coord.y, bullet._angle),
    _damage(bullet._damage),
    _speed(bullet._speed),
    _recoilForce(bullet._recoilForce),
    _impact(bullet._impact),
    _penetration(bullet._penetration),
    _maxDistance(bullet._maxDistance),
    _hitCount(0),
    _v(bullet._v),
    _distance(bullet._distance),
    _ownVertexArray(sf::Quads, 4),
    _done(bullet._done)
{
    _type = EntityTypes::BULLET;
}

Bullet::~Bullet()
{
}

void Bullet::kill(GameWorld* world)
{
    this->remove();
}

void Bullet::init(const Vec2& pos, float baseAngle)
{
    m_coord = pos;
    _angle += baseAngle;

    _distance = 0.0f;
    _hitCount = 0;
    _done = false;
    _v.x = _speed * std::cos(_angle);
    _v.y = _speed * std::sin(_angle);

    _ownVertexArray[0].texCoords = sf::Vector2f(0, 0);
    _ownVertexArray[1].texCoords = sf::Vector2f(0, 500);
    _ownVertexArray[2].texCoords = sf::Vector2f(235, 500);
    _ownVertexArray[3].texCoords = sf::Vector2f(235, 0);

    const sf::Color tracerColor(255, 232, 165, 225);
    for (int i = 0; i < 4; ++i)
        _ownVertexArray[i].color = tracerColor;

    updateQuad();
}

void Bullet::updateQuad()
{
    const float halfLen = 20.0f;
    const float halfWidth = 2.4f;
    const float ca = std::cos(_angle);
    const float sa = std::sin(_angle);
    const float nx = -sa * halfWidth;
    const float ny =  ca * halfWidth;
    const float fx =  ca * halfLen;
    const float fy =  sa * halfLen;

    _ownVertexArray[0].position = sf::Vector2f(m_coord.x + fx + nx, m_coord.y + fy + ny);
    _ownVertexArray[1].position = sf::Vector2f(m_coord.x - fx + nx, m_coord.y - fy + ny);
    _ownVertexArray[2].position = sf::Vector2f(m_coord.x - fx - nx, m_coord.y - fy - ny);
    _ownVertexArray[3].position = sf::Vector2f(m_coord.x + fx - nx, m_coord.y + fy - ny);
}

bool Bullet::hasHit(EntityID id) const
{
    for (int i = 0; i < _hitCount; ++i)
    {
        if (_hitEntities[i] == id)
            return true;
    }
    return false;
}

void Bullet::markHit(EntityID id)
{
    if (_hitCount < 8)
    {
        _hitEntities[_hitCount++] = id;
    }
}

void Bullet::update(GameWorld& world)
{
    if (_done)
        return;

    const float stepSize = CELL_SIZE * 0.5f;
    const int steps = std::max(1, static_cast<int>(std::ceil(_speed / stepSize)));
    const Vec2 stepVec(_v.x / steps, _v.y / steps);

    for (int s = 0; s < steps && !_done; ++s)
    {
        m_coord.move2D(stepVec);
        _distance += _speed / steps;

        if (!world.isInLevelBounds(m_coord) || _distance > _maxDistance)
        {
            _done = true;
            break;
        }

        GridCell* bodies = world.getBodiesAt(m_coord);
        if (bodies)
        {
            for (int i = bodies->_maxIndex; i--; )
            {
                U2DBody_ptr body = GameWorld::getBodyByID(bodies->_bodiesID[i]);
                if (!body)
                    continue;

                WorldEntity* entity = body->getEntity();
                if (entity && !entity->isDying() && !entity->isDone() &&
                    entity->getType() == EntityTypes::ZOMBIE &&
                    !hasHit(entity->getID()) &&
                    collidesWith(m_coord, entity))
                {
                    markHit(entity->getID());

                    // Realistic close-range stopping power bonus
                    float origDamage = _damage;
                    if (_distance < 150.0f)
                        _damage *= 1.18f;

                    _recoilForce = (_penetration == 0) ? _impact : _impact * 0.6f;
                    --_penetration;
                    entity->hit(this, &world);

                    // Energy loss on penetration through flesh
                    _damage = origDamage * 0.65f;
                    _v = _v * 0.85f;
                    _speed *= 0.85f;

                    if (_penetration < 0)
                    {
                        _done = true;
                        break;
                    }
                }
            }
        }
    }

    updateQuad();
}

void Bullet::render()
{
    const float minRenderDist = 18.0f;
    if (!_done && _distance > minRenderDist && GameRender::isVisible(this))
    {
        GameRender::addQuad(_textureID, _ownVertexArray, RenderLayer::RENDER);
        GameRender::addQuad(_textureID, _ownVertexArray, RenderLayer::BLOOM);

        if (GameRender::getNightBlend() > 0.05f)
        {
            Light light;
            light.position  = getCoord();
            light.color     = sf::Color(255, 165, 65);
            light.intensity = 0.65f * GameRender::getNightBlend();
            light.radius    = 34.0f;
            GameRender::getLightEngine().addTempLight(light);
        }
    }
}

bool Bullet::collidesWith(const Vec2& probePos, WorldEntity* entity) const
{
    float scale = 1.0f;
    if (entity->getType() == EntityTypes::ZOMBIE)
        scale = static_cast<const Zombie*>(entity)->getSizeScale();

    const float hitRadius = CELL_SIZE * (0.95f * scale + 0.15f);
    Vec2 vec(entity->getCoord(), probePos);
    return vec.getNorm2() < hitRadius * hitRadius;
}

void Bullet::init()
{
    _textureID = GameRender::registerTexture("data/textures/bullet.png");
}

Vec2 Bullet::getImpactForce() const
{
    return Vec2(_v.x * _recoilForce, _v.y * _recoilForce);
}
