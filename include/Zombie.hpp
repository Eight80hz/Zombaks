#ifndef ZOMBIE_HPP_INCLUDED
#define ZOMBIE_HPP_INCLUDED

#include "System/StandardEntity.hpp"
#include "System/LifeForm.hpp"
#include "System/ChainedObject.hpp"

enum class ZombieVariant
{
    WALKER,        // Standard infected, varied worn civilian clothing tints
    SMALL_RUNNER,  // Small, nimble, fast sprinter, low HP
    STALKER,       // Lean bloodied infected, aggressive flanking & fast turns
    HEAVY_WORKER,  // Stocky armored/workwear infected, tough HP & knockback resist
    BRUTE          // Large hulking zombie, high HP, heavy hits, slower
};

class Zombie : public StandardEntity<Zombie>, public LifeForm
{
    enum ZombieState
    {
        IDLE,
        MOVING,
        ATTACKING
    };

public:
    Zombie();
    Zombie(float x, float y, ZombieVariant variant = ZombieVariant::WALKER);
    ~Zombie();

    void initPhysics(GameWorld* world) override;
    void setTarget(EntityID target);
    void hit(WorldEntity* entity, GameWorld* gameWorld) override;
    void update(GameWorld& world) override;
    void render() override;
    void setMarked(bool b) { _marked = b; }
    void kill(GameWorld* world) override;

    bool  isDone() const override { return _done; }
    bool  isMarked() const { return _marked; }
    float getSizeScale() const { return _sizeScale; }
    ZombieVariant getVariant() const { return _variant; }

    static ZombieVariant pickVariantForWave(int wave);
    static void initialize();

private:
    ZombieVariant _variant;
    float _speed;
    float _turnSpeed;
    float _dmg;
    float _sizeScale;
    float _animRate;
    float _knockbackResist;
    float _attackRange;
    float _flankSign;
    float _flankStrength;
    float _retargetTimer;
    float _staggerTimer;
    float _hitFlashTimer;
    bool  _damageDealtInSwing;
    bool  _marked;
    bool  _done;
    bool  _killCounted;

    sf::Color _clothTint;

    ZombieState _currentState;

    EntityID  _target;
    Animation _currentAnimation;

    sf::VertexArray  _vertexArray;
    static uint64_t  _moveTextureID;
    static uint64_t  _attackTextureID;

    static Animation _moveAnimation;
    static Animation _attackAnimation;

    void _getTarget(GameWorld& world, bool allowSwitch);
    void _applyArchetype(ZombieVariant variant);
};

#endif // ZOMBIE_HPP_INCLUDED
