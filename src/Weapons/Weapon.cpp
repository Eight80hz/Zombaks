#include "Weapons/Weapon.hpp"
#include "System/Utils.hpp"
#include <cmath>

Weapon::Weapon() :
    _damage(20.0f),
    _reloadCooldown(1.4f),
    _tacticalReloadCooldown(1.15f),
    _recoil(0.0f),
    _recoilDecay(2.2f),
    _baseSpread(0.015f),
    _recoilSpread(0.06f),
    _moveSpread(0.025f),
    _moveSpreadFactor(0.0f),
    _recoilKick(1.5f),
    _fireDist(1.5f),
    _effectiveRange(420.0f),
    _bulletOut(30.0f, 8.0f),
    _fireOut(44.0f, 8.0f),
    _shellsOut(12.0f, 6.0f),
    _magazineSize(30),
    _currentAmmo(30),
    _totalAmmo(999999),
    _releasedTrigger(true),
    _shellByShellReload(false),
    _name("WEAPON")
{
}

bool Weapon::isReady() const
{
    return m_fireCooldown.isReady() && _currentAmmo > 0;
}

Vec2 Weapon::getFireOutPosition(const WorldEntity* entity) const
{
    return transformVec(_fireOut, entity->getAngle(), entity->getCoord());
}

void Weapon::reload()
{
    size_t neededAmmo = _magazineSize - _currentAmmo;
    size_t availableAmmo = std::min(_totalAmmo, neededAmmo);
    _currentAmmo += availableAmmo;
    _totalAmmo -= availableAmmo;
}

void Weapon::reloadOneShell()
{
    if (_currentAmmo < _magazineSize && _totalAmmo > 0)
    {
        ++_currentAmmo;
        --_totalAmmo;
    }
}

void Weapon::update()
{
    _recoil -= DT * _recoilDecay;
    if (_recoil < 0.0f)
        _recoil = 0.0f;

    m_fireCooldown.update(DT);
}

float Weapon::computeAimAngle(const WorldEntity* entity, const Vec2& muzzlePos, const Vec2* targetPos) const
{
    if (targetPos)
    {
        float dx = targetPos->x - muzzlePos.x;
        float dy = targetPos->y - muzzlePos.y;
        float dist2 = dx * dx + dy * dy;
        if (dist2 > 55.0f * 55.0f)
        {
            return std::atan2(dy, dx);
        }
    }
    return entity->getAngle();
}
