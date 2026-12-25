#ifndef WEAPON_HPP_INCLUDED
#define WEAPON_HPP_INCLUDED

#include <string>
#include <list>
#include <algorithm>
#include "System/Animation.hpp"
#include "Bullet.hpp"
#include "Props/BulletShell.hpp"
#include "System/Cooldown.hpp"

class GameWorld;

class Weapon
{
public:
    Weapon();
    virtual ~Weapon() = default;

    const std::string& getName() const { return _name; }
    float getRecoil()          const { return _recoil; }
    float getFireDist()        const { return _fireDist; }
    float getRecoilKick()      const { return _recoilKick; }
    float getReloadDuration()  const { return isMagEmpty() ? _reloadCooldown : _tacticalReloadCooldown; }
    float getSpreadAngle()     const { return _baseSpread + _recoil * _recoilSpread + _moveSpreadFactor * _moveSpread; }
    float getEffectiveRange()  const { return _effectiveRange; }
    bool  isShellByShell()     const { return _shellByShellReload; }
    bool  isReady()            const;
    bool  isFull()             const { return _currentAmmo >= _magazineSize; }
    bool  isEmpty()            const { return _totalAmmo == 0; }
    bool  isMagEmpty()         const { return _currentAmmo == 0; }
    bool  canReload()          const { return !isFull() && !isEmpty(); }

    void  setMoveSpreadFactor(float factor) { _moveSpreadFactor = factor; }

    size_t getMagazineSize() const { return _magazineSize; }
    size_t getCurrentAmmo()  const { return _currentAmmo; }
    size_t getTotalAmmo()    const { return _totalAmmo; }

    Animation& getShootAnimation()  { return _shootAnimation; }
    Animation& getMoveAnimation()   { return _moveAnimation; }
    Animation& getIdleAnimation()   { return _idleAnimation; }
    Animation& getReloadAnimation() { return _reloadAnimation; }

    virtual Vec2 getFireOutPosition(const WorldEntity* entity) const;
    virtual bool fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos = nullptr) = 0;
    virtual void reload();
    virtual void reloadOneShell();
    virtual void update();

    void releaseTrigger() { _releasedTrigger = true; }

protected:
    float computeAimAngle(const WorldEntity* entity, const Vec2& muzzlePos, const Vec2* targetPos) const;

    float _damage;
    float _reloadCooldown;
    float _tacticalReloadCooldown;
    float _recoil;
    float _recoilDecay;
    float _baseSpread;
    float _recoilSpread;
    float _moveSpread;
    float _moveSpreadFactor;
    float _recoilKick;
    float _fireDist;
    float _effectiveRange;

    Vec2 _bulletOut;
    Vec2 _fireOut;
    Vec2 _shellsOut;

    Cooldown m_fireCooldown;

    size_t _magazineSize;
    size_t _currentAmmo;
    size_t _totalAmmo;

    bool   _releasedTrigger;
    bool   _shellByShellReload;

    std::string _name;

    Animation   _shootAnimation;
    Animation   _moveAnimation;
    Animation   _reloadAnimation;
    Animation   _idleAnimation;
};

#endif // WEAPON_HPP_INCLUDED
