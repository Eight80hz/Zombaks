#include "Bot.hpp"
#include "System/GameWorld.hpp"
#include "System/Utils.hpp"
#include "Zombie.hpp"
#include "Hunter.hpp"

#include <cmath>
#include <algorithm>

namespace
{
    float wrapAngleBot(float a)
    {
        while (a > PI)  a -= PI2;
        while (a < -PI) a += PI2;
        return a;
    }
}

Bot::Bot() :
    HunterBase(0, 0),
    m_target(nullptr),
    m_getTargetCount(0),
    m_retargetTimer(0.0f),
    m_formationAngle(0.0f)
{
    _isPlayer = false;
}

Bot::Bot(float x, float y, int weaponIndex) :
    HunterBase(x, y),
    m_target(nullptr),
    m_getTargetCount(0),
    m_retargetTimer(0.2f),
    m_formationAngle(getRandFloat(0.0f, PI2))
{
    _isPlayer = false;
    _maxLife  = 130.0f;
    _life     = 130.0f;
    _speed    = 190.0f;

    selectWeapon(weaponIndex);

    Light light;
    light.color     = sf::Color(255, 165, 65);
    light.intensity = 1.0f;
    light.radius    = 0.0f;
    _shootLight = GameRender::getLightEngine().addDurableLight(light);

    Light flash_light;
    flash_light.color     = sf::Color(235, 244, 255);
    flash_light.intensity = 0.55f;
    flash_light.radius    = 390.0f;
    flash_light.width     = 48.0f;
    _flashlight = GameRender::getLightEngine().addDurableLight(flash_light);

    Light little_light;
    little_light.color     = sf::Color(200, 215, 240);
    little_light.intensity = 0.22f;
    little_light.radius    = 85.0f;
    _littleLight = GameRender::getLightEngine().addDurableLight(little_light);
}

void Bot::kill(GameWorld* world)
{
    world->removeBody(m_bodyID);
    clearLights();
    clearWeapons();
    this->remove();
}

void Bot::update(GameWorld& world)
{
    m_coord = getBodyCoord();
    HunterBase::update(world);

    if (!_currentWeapon)
        return;

    _currentWeapon->update();
    computeControls(world);
    _time += DT;

    if (_state == RELOADING)
    {
        updateReload(true);
        if (_state != RELOADING)
            _changeAnimation(_currentWeapon->getIdleAnimation(), false);
    }
    else if (_state == SHOOTING)
    {
        if (_currentWeapon->isMagEmpty())
        {
            startReload(true);
        }
        else
        {
            // Release trigger for semi-auto Pistol bots between shots
            _currentWeapon->releaseTrigger();
            if (_currentWeapon->fire(&world, this, m_target ? &m_target->getCoord() : nullptr))
            {
                _shootAnimTimer = 0.08f;
                _changeAnimation(_currentWeapon->getShootAnimation(), false);
            }
        }
    }

    if (_shootAnimTimer > 0.0f)
        _shootAnimTimer = std::max(0.0f, _shootAnimTimer - DT);

    if (_state != RELOADING && _shootAnimTimer <= 0.0f)
    {
        if (_state == MOVING && _lastState != MOVING)
            _changeAnimation(_currentWeapon->getMoveAnimation(), false);
        else if (_state == IDLE && _lastState != IDLE)
            _changeAnimation(_currentWeapon->getIdleAnimation(), false);
    }

    float nightBlend = GameRender::getNightBlend();
    Vec2 firePos = _currentWeapon->getFireOutPosition(this);
    if (_shootLight)
    {
        _shootLight->radius = (_shootAnimTimer > 0.02f) ? 320.0f : 0.0f;
        _shootLight->position = firePos;
    }
    if (_littleLight)
    {
        _littleLight->position = m_coord;
        _littleLight->intensity = 0.22f * nightBlend;
    }
    if (_flashlight)
    {
        _flashlight->position = firePos;
        _flashlight->angle = getAngle() + PI;
        _flashlight->intensity = 0.55f * nightBlend;
    }
}

void Bot::computeControls(GameWorld& world)
{
    if (m_target && (m_target->isDying() || m_target->isDone()))
        m_target = nullptr;

    m_retargetTimer -= DT;
    if (!m_target || m_retargetTimer <= 0.0f)
    {
        m_retargetTimer = 0.35f;
        getTarget(&world);
    }

    const float effectiveRange = _currentWeapon ? _currentWeapon->getEffectiveRange() : 380.0f;
    const float safeDist = (_weaponRank == 1) ? 130.0f : 175.0f;

    if (m_target)
    {
        float dx = m_target->getCoord().x - m_coord.x;
        float dy = m_target->getCoord().y - m_coord.y;
        float dist = std::sqrt(dx * dx + dy * dy);

        if (dist > 0.001f)
        {
            float targetAngle = std::atan2(dy, dx);
            float diff = wrapAngleBot(targetAngle - _angle);
            float maxTurn = 8.5f * DT;
            _angle += std::max(-maxTurn, std::min(maxTurn, diff));

            float nx = dx / dist;
            float ny = dy / dist;

            // Interrupt shotgun reload if a zombie rushes very close and a shell is loaded
            if (dist < 115.0f && _state == RELOADING && _currentWeapon->isShellByShell() && _currentWeapon->getCurrentAmmo() > 0)
            {
                _state = IDLE;
                _reloadTimer = 0.0f;
            }

            // If reloading, kite away from nearby zombies!
            if (_state == RELOADING)
            {
                if (dist < 250.0f)
                {
                    move(-nx * _speed * 0.9f, -ny * _speed * 0.9f);
                    _feetAngle = std::atan2(-ny, -nx);
                    _feetTime += DT * 0.9f;
                }
                else
                {
                    move(0.0f, 0.0f);
                }
                return;
            }

            if (dist < effectiveRange && std::abs(diff) < 0.32f)
            {
                _changeState(SHOOTING);
                if (dist < safeDist)
                {
                    // Backpedal while firing!
                    move(-nx * _speed * 0.85f, -ny * _speed * 0.85f);
                    _feetAngle = std::atan2(-ny, -nx);
                    _feetTime += DT * 0.85f;
                }
                else
                {
                    move(0.0f, 0.0f);
                    _feetAngle = _angle;
                }
            }
            else if (dist >= effectiveRange)
            {
                // Advance toward threat (or regroup with player if threat is very far)
                if (dist > 650.0f && _currentWeapon->canReload() &&
                    _currentWeapon->getCurrentAmmo() <= _currentWeapon->getMagazineSize() / 2)
                {
                    startReload(true);
                    move(0.0f, 0.0f);
                }
                else
                {
                    move(nx * _speed * 0.8f, ny * _speed * 0.8f);
                    _feetAngle = std::atan2(ny, nx);
                    _feetTime += DT * 0.8f;
                    _changeState(MOVING);
                }
            }
            else
            {
                move(0.0f, 0.0f);
                _feetAngle = _angle;
                _changeState(IDLE);
            }
        }
    }
    else
    {
        // No zombies around: proactively reload if not full, and follow player in loose formation
        if (_state != RELOADING && _currentWeapon && _currentWeapon->canReload())
        {
            startReload(true);
        }

        Hunter* leader = nullptr;
        Hunter::getNext(leader);
        if (leader && !leader->isDone() && !leader->isDying())
        {
            float goalX = leader->getCoord().x + std::cos(m_formationAngle) * 140.0f;
            float goalY = leader->getCoord().y + std::sin(m_formationAngle) * 140.0f;
            float dx = goalX - m_coord.x;
            float dy = goalY - m_coord.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > 60.0f)
            {
                float a = std::atan2(dy, dx);
                float diff = wrapAngleBot(a - _angle);
                _angle += std::max(-6.0f * DT, std::min(6.0f * DT, diff));
                _feetAngle = a;
                move(std::cos(a) * _speed * 0.75f, std::sin(a) * _speed * 0.75f);
                _feetTime += DT * 0.75f;
                _changeState(MOVING);
                return;
            }
        }

        move(0.0f, 0.0f);
        _changeState(IDLE);
    }
}

void Bot::getTarget(GameWorld* world)
{
    ++m_getTargetCount;
    Zombie* zombie = nullptr;
    Zombie* target = nullptr;
    float minDist  = -1.0f;

    while (Zombie::getNext(zombie))
    {
        if (zombie->isDying() || zombie->isDone())
            continue;

        Vec2 v(zombie->getCoord(), m_coord);
        float dist = v.getNorm2();

        if (dist < minDist || minDist < 0.0f)
        {
            minDist = dist;
            target = zombie;
        }
    }

    m_target = target;
}

void Bot::hit(WorldEntity* entity, GameWorld* gameWorld)
{
    if (entity && entity->getType() == EntityTypes::ZOMBIE && !entity->isDone())
    {
        m_target = entity;
    }
}

void Bot::initialize()
{
    // Shared assets initialized by HunterBase::init()
}
