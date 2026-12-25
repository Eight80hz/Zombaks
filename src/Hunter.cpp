#include "Hunter.hpp"
#include "System/Config.hpp"
#include "System/GameWorld.hpp"
#include "System/SoundPlayer.hpp"
#include "System/Utils.hpp"

#include <cmath>
#include <algorithm>

namespace
{
    float lerpAngle(float current, float target, float factor)
    {
        float diff = target - current;
        while (diff > PI)  diff -= PI2;
        while (diff < -PI) diff += PI2;
        return current + diff * factor;
    }
}

Hunter::Hunter() :
    HunterBase(),
    _vel(0.0f, 0.0f),
    _isMoving(false),
    _isSprinting(false)
{
    _isPlayer = true;
}

Hunter::Hunter(float x, float y) :
    HunterBase(x, y),
    _vel(0.0f, 0.0f),
    _isMoving(false),
    _isSprinting(false)
{
    _isPlayer = true;

    Light light;
    light.color     = sf::Color(255, 165, 65);
    light.intensity = 1.0f;
    light.radius    = 0.0f;

    Light flash_light;
    flash_light.color     = sf::Color(255, 250, 232);
    flash_light.intensity = 0.72f;
    flash_light.radius    = 490.0f;
    flash_light.width     = 54.0f;

    Light little_light;
    little_light.color     = sf::Color(215, 224, 255);
    little_light.intensity = 0.30f;
    little_light.radius    = 115.0f;

    _shootLight  = GameRender::getLightEngine().addDurableLight(light);
    _flashlight  = GameRender::getLightEngine().addDurableLight(flash_light);
    _littleLight = GameRender::getLightEngine().addDurableLight(little_light);
}

void Hunter::kill(GameWorld* world)
{
    world->removeBody(m_bodyID);
    clearLights();
    clearWeapons();
    this->remove();
}

void Hunter::updateControls(EventManager& em, GameWorld& world)
{
    float inputX = 0.0f;
    float inputY = 0.0f;

    if (em.isKeyPressed(sf::Keyboard::W) || em.isKeyPressed(sf::Keyboard::Up))
        inputY -= 1.0f;
    if (em.isKeyPressed(sf::Keyboard::S) || em.isKeyPressed(sf::Keyboard::Down))
        inputY += 1.0f;
    if (em.isKeyPressed(sf::Keyboard::A) || em.isKeyPressed(sf::Keyboard::Left))
        inputX -= 1.0f;
    if (em.isKeyPressed(sf::Keyboard::D) || em.isKeyPressed(sf::Keyboard::Right))
        inputX += 1.0f;

    _isMoving = (inputX != 0.0f || inputY != 0.0f);
    if (inputX != 0.0f && inputY != 0.0f)
    {
        const float invSqrt2 = 0.70710678f;
        inputX *= invSqrt2;
        inputY *= invSqrt2;
    }

    bool wantsSprint = _isMoving && em.isKeyPressed(sf::Keyboard::LShift) && !_clicking;
    if (_staminaExhausted && _stamina >= 25.0f)
        _staminaExhausted = false;

    _isSprinting = wantsSprint && !_staminaExhausted && _stamina > 0.0f;
    if (_isSprinting)
    {
        _stamina -= 34.0f * DT;
        if (_stamina <= 0.0f)
        {
            _stamina = 0.0f;
            _staminaExhausted = true;
            _isSprinting = false;
        }
    }
    else
    {
        _stamina = std::min(100.0f, _stamina + 22.0f * DT);
    }

    // Subtle weapon handling weight (pistol slightly lighter/faster, shotgun slightly heavier when firing)
    float weaponSpeedMod = 1.0f;
    if (_weaponRank == 2) weaponSpeedMod = 1.06f; // Pistol agility
    else if (_weaponRank == 1 && _shootAnimTimer > 0.0f) weaponSpeedMod = 0.85f;

    float targetSpeed = (_isSprinting ? (_speed * 1.42f) : _speed) * weaponSpeedMod;
    Vec2 targetVel(inputX * targetSpeed, inputY * targetSpeed);
    float smoothRate = std::min(1.0f, (_isMoving ? 20.0f : 16.0f) * DT);

    _vel.x += (targetVel.x - _vel.x) * smoothRate;
    _vel.y += (targetVel.y - _vel.y) * smoothRate;
    if (!_isMoving && (_vel.x * _vel.x + _vel.y * _vel.y) < 4.0f)
    {
        _vel.x = 0.0f;
        _vel.y = 0.0f;
    }

    move(_vel.x, _vel.y);

    float speedMag = std::sqrt(_vel.x * _vel.x + _vel.y * _vel.y);
    if (_currentWeapon)
    {
        _currentWeapon->setMoveSpreadFactor(speedMag / _speed);
    }

    if (speedMag > 15.0f)
    {
        float moveAngle = std::atan2(_vel.y, _vel.x);
        _feetAngle = lerpAngle(_feetAngle, moveAngle, std::min(1.0f, 14.0f * DT));
        _feetTime += DT * (speedMag / _speed);

        _stepCooldown.setDelay(_isSprinting ? 0.27f : 0.38f);
        _stepCooldown.update(DT);
        if (_stepCooldown.isReady() && !_stepSounds.empty())
        {
            size_t soundID = static_cast<size_t>(getRandInt(0, static_cast<int>(_stepSounds.size()) - 1));
            SoundPlayer::playInstanceOf(_stepSounds[soundID], 20.0f, getRandFloat(0.9f, 1.12f));
            _stepCooldown.reset();
        }
    }
    else
    {
        _feetAngle = lerpAngle(_feetAngle, _angle, std::min(1.0f, 10.0f * DT));
    }

    // Weapon switching: 1, 2, 3, Q, or Mouse Wheel
    if (em.isKeyPressed(sf::Keyboard::Num1))
        selectWeapon(0);
    else if (em.isKeyPressed(sf::Keyboard::Num2))
        selectWeapon(1);
    else if (em.isKeyPressed(sf::Keyboard::Num3))
        selectWeapon(2);

    float scroll = em.consumeScrollDelta();
    if (scroll > 0.0f)
        selectWeapon(_weaponRank - 1);
    else if (scroll < 0.0f)
        selectWeapon(_weaponRank + 1);

    if (em.isKeyPressed(sf::Keyboard::Q))
    {
        if (_releasedWeaponSwap)
        {
            selectWeapon(_weaponRank + 1);
            _releasedWeaponSwap = false;
        }
    }
    else
    {
        _releasedWeaponSwap = true;
    }

    // Accurate world-space mouse aiming
    Vec2 mouseWorld = em.getMouseWorldPosition();
    float aimDx = mouseWorld.x - m_coord.x;
    float aimDy = mouseWorld.y - m_coord.y;
    if (aimDx * aimDx + aimDy * aimDy > 1.0f)
    {
        _angle = std::atan2(aimDy, aimDx);
    }

    // Manual reload
    if (em.isKeyPressed(sf::Keyboard::R) && _currentWeapon && _currentWeapon->canReload())
    {
        startReload(true);
    }

    // Shooting (with realistic shotgun reload interrupt & empty click!)
    bool wasClicking = _clicking;
    _clicking = em.isLeftMousePressed();
    if (!_clicking && _currentWeapon)
    {
        _currentWeapon->releaseTrigger();
    }

    if (_clicking && _currentWeapon)
    {
        // Tactical shotgun interrupt: cancel shell-by-shell reload if at least 1 shell is chambered
        if (_state == RELOADING && _currentWeapon->isShellByShell() && _currentWeapon->getCurrentAmmo() > 0)
        {
            _state = IDLE;
            _reloadTimer = 0.0f;
        }

        if (_state != RELOADING)
        {
            if (_currentWeapon->isMagEmpty())
            {
                if (!wasClicking)
                    SoundPlayer::playSFX(SynthSFX::DRY_FIRE, 48.0f, 1.0f);
                if (_currentWeapon->canReload())
                    startReload(true);
            }
            else if (_currentWeapon->fire(&world, this, &mouseWorld))
            {
                _shootAnimTimer = 0.09f;
                _changeAnimation(_currentWeapon->getShootAnimation(), false);
                GameRender::addScreenShake(_currentWeapon->getRecoilKick());
            }
        }
    }
}

void Hunter::update(GameWorld& world)
{
    m_coord = getBodyCoord();
    HunterBase::update(world);

    if (!_currentWeapon)
        return;

    _currentWeapon->update();
    updateControls(world.getEventsMutable(), world);

    _time += DT;

    if (_state == RELOADING)
    {
        updateReload(true);
        if (_state != RELOADING)
        {
            _state = _isMoving ? MOVING : IDLE;
            _changeAnimation(_isMoving ? _currentWeapon->getMoveAnimation() : _currentWeapon->getIdleAnimation(), false);
        }
    }
    else
    {
        if (_shootAnimTimer > 0.0f)
        {
            _shootAnimTimer = std::max(0.0f, _shootAnimTimer - DT);
            _changeState(SHOOTING);
        }
        else if (_isMoving)
        {
            _changeState(MOVING);
        }
        else
        {
            _changeState(IDLE);
        }

        if (_state == MOVING && _lastState != MOVING)
            _changeAnimation(_currentWeapon->getMoveAnimation(), false);
        else if (_state == IDLE && _lastState != IDLE)
            _changeAnimation(_currentWeapon->getIdleAnimation(), false);
    }

    float nightBlend = GameRender::getNightBlend();
    Vec2 firePos = _currentWeapon->getFireOutPosition(this);
    if (_shootLight)
    {
        _shootLight->radius = (_shootAnimTimer > 0.03f) ? 380.0f : 0.0f;
        _shootLight->position = firePos;
    }
    if (_littleLight)
    {
        _littleLight->position = m_coord;
        _littleLight->intensity = 0.30f * nightBlend;
    }
    if (_flashlight)
    {
        _flashlight->position = firePos;
        _flashlight->angle = getAngle() + PI;
        _flashlight->intensity = 0.72f * nightBlend;
    }
}

void Hunter::initialize()
{
    HunterBase::init();
}
