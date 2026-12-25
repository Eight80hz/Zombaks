#ifndef HUNTERBASE_HPP_INCLUDED
#define HUNTERBASE_HPP_INCLUDED

#include <vector>

#include "System/LifeForm.hpp"
#include "System/Animation.hpp"

#include "Weapons/Weapons.hpp"
#include "LightEngine/LightEngine.hpp"

class HunterBase : public WorldEntity, public LifeForm
{
public:
    enum HunterState
    {
        IDLE,
        MOVING,
        SHOOTING,
        RELOADING
    };

    HunterBase();
    HunterBase(float x, float y);
    virtual ~HunterBase();

    void update(GameWorld& world) override;
    void initPhysics(GameWorld* world) override;
    void render() override;

    HunterState getCurrentState() const { return _state; }
    bool isDone() const override { return _life <= 0.0f; }

    void hit(WorldEntity* entity, GameWorld* gameWorld) override;
    void addLife(float life) override;

    int32_t getLife() const { return static_cast<int32_t>(_life < 0.0f ? 0.0f : _life); }
    float   getMaxLife() const { return _maxLife; }
    float   getStamina() const { return _stamina; }
    float   getDamageFlash() const { return _damageFlash; }
    bool    isReloading() const { return _state == RELOADING; }
    float   getReloadProgress() const;

    Weapon* getCurrentWeapon() const { return _currentWeapon; }
    int     getWeaponRank() const { return _weaponRank; }
    int     getWeaponCount() const { return static_cast<int>(_weapons.size()); }
    const std::vector<Weapon*>& getWeapons() const { return _weapons; }

    static void init();

protected:
    void clearWeapons();
    void clearLights();
    void selectWeapon(int index);
    void startReload(bool playAudio = true);
    void updateReload(bool playAudio = true);

    std::vector<Weapon*> _weapons;

    Weapon*     _currentWeapon;
    int         _weaponRank;
    bool        _releasedWeaponSwap;
    bool        _clicking;
    bool        _isPlayer;
    float       _maxLife;
    float       _stamina;
    bool        _staminaExhausted;
    float       _angleTarget;
    float       _feetAngle;
    float       _reloadTimer;
    float       _reloadDuration;
    float       _shootAnimTimer;
    float       _damageFlash;
    float       _invulnTimer;
    HunterState _state;
    HunterState _lastState;
    Cooldown    _stepCooldown;

    sf::VertexArray _vertexArray;

    Light* _shootLight;
    Light* _flashlight;
    Light* _littleLight;

    float            _feetTime;
    static Animation _feetAnimation;
    static uint64_t  _feetTextureID;
    static std::vector<uint64_t> _stepSounds;

    void _changeState(HunterState state);
    void _changeAnimation(Animation& anim, bool wait = true);
};

#endif // HUNTERBASE_HPP_INCLUDED
