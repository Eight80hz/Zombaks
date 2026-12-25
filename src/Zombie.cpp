#include "Zombie.hpp"
#include "System/GameWorld.hpp"
#include "System/GameRender.hpp"
#include "System/SoundPlayer.hpp"
#include "Props/Props.hpp"
#include "Bot.hpp"
#include "System/Utils.hpp"
#include "Hunter.hpp"

#include <cmath>
#include <algorithm>

uint64_t  Zombie::_moveTextureID = 0;
uint64_t  Zombie::_attackTextureID = 0;
Animation Zombie::_moveAnimation(3, 6, 288, 311, 17, 20);
Animation Zombie::_attackAnimation(3, 3, 954 / 3, 882 / 3, 9, 18);

namespace
{
    float wrapAngle(float a)
    {
        while (a > PI)  a -= PI2;
        while (a < -PI) a += PI2;
        return a;
    }

    // Realistic muted civilian/workwear clothing tints (preserves sprite detail & shading)
    sf::Color pickWalkerTint()
    {
        static const sf::Color palette[] = {
            sf::Color(225, 225, 220), // weathered gray/white
            sf::Color(188, 205, 228), // faded denim blue
            sf::Color(218, 204, 178), // dusty khaki / tan
            sf::Color(188, 205, 178), // olive drab
            sf::Color(175, 178, 186), // charcoal jacket
            sf::Color(212, 185, 175), // worn brown/rust
            sf::Color(198, 186, 205), // muted plum/slate
        };
        return palette[getRandInt(0, 6)];
    }

    sf::Color pickRunnerTint()
    {
        static const sf::Color palette[] = {
            sf::Color(215, 228, 232), // pale hoodie
            sf::Color(232, 212, 182), // light hoodie/shirt
            sf::Color(190, 212, 235), // blue sportswear
            sf::Color(220, 195, 195), // dusty rose/stained
        };
        return palette[getRandInt(0, 3)];
    }

    sf::Color pickWorkerTint()
    {
        static const sf::Color palette[] = {
            sf::Color(168, 178, 192), // dark blue work overalls
            sf::Color(208, 182, 142), // faded safety ochre/tan
            sf::Color(162, 170, 165), // heavy dark slate
        };
        return palette[getRandInt(0, 2)];
    }

    sf::Color pickBruteTint()
    {
        static const sf::Color palette[] = {
            sf::Color(165, 152, 148), // dark bruised earth
            sf::Color(152, 165, 152), // weathered dark olive
            sf::Color(172, 158, 164), // heavy charcoal-violet
        };
        return palette[getRandInt(0, 2)];
    }
}

ZombieVariant Zombie::pickVariantForWave(int wave)
{
    int roll = getRandInt(0, 99);
    if (wave <= 1)
    {
        // Mostly walkers + some small fast runners
        if (roll < 24) return ZombieVariant::SMALL_RUNNER;
        return ZombieVariant::WALKER;
    }
    if (wave == 2)
    {
        if (roll < 24) return ZombieVariant::SMALL_RUNNER;
        if (roll < 42) return ZombieVariant::STALKER;
        if (roll < 52) return ZombieVariant::HEAVY_WORKER;
        return ZombieVariant::WALKER;
    }
    // Wave 3+: full realistic mix
    int bruteChance = std::min(16, 6 + (wave - 3) * 2);
    int heavyChance = std::min(22, 12 + (wave - 3) * 2);
    if (roll < bruteChance) return ZombieVariant::BRUTE;
    if (roll < bruteChance + heavyChance) return ZombieVariant::HEAVY_WORKER;
    if (roll < bruteChance + heavyChance + 20) return ZombieVariant::SMALL_RUNNER;
    if (roll < bruteChance + heavyChance + 36) return ZombieVariant::STALKER;
    return ZombieVariant::WALKER;
}

Zombie::Zombie() :
    StandardEntity(),
    _variant(ZombieVariant::WALKER),
    _speed(105.0f),
    _turnSpeed(4.5f),
    _dmg(8.0f),
    _sizeScale(1.0f),
    _animRate(1.0f),
    _knockbackResist(1.0f),
    _attackRange(42.0f),
    _flankSign(1.0f),
    _flankStrength(0.25f),
    _retargetTimer(0.0f),
    _staggerTimer(0.0f),
    _hitFlashTimer(0.0f),
    _damageDealtInSwing(false),
    _marked(false),
    _done(false),
    _killCounted(false),
    _clothTint(sf::Color::White),
    _currentState(IDLE),
    _target(ENTITY_NULL),
    _vertexArray(sf::Quads, 4)
{
}

Zombie::Zombie(float x, float y, ZombieVariant variant) :
    StandardEntity(x, y, getRandFloat(0.0f, PI2)),
    _variant(variant),
    _speed(105.0f),
    _turnSpeed(4.5f),
    _dmg(8.0f),
    _sizeScale(1.0f),
    _animRate(1.0f),
    _knockbackResist(1.0f),
    _attackRange(42.0f),
    _flankSign(getRandInt(0, 1) ? 1.0f : -1.0f),
    _flankStrength(getRandFloat(0.18f, 0.42f)),
    _retargetTimer(getRandFloat(0.05f, 0.45f)),
    _staggerTimer(0.0f),
    _hitFlashTimer(0.0f),
    _damageDealtInSwing(false),
    _marked(false),
    _done(false),
    _killCounted(false),
    _clothTint(sf::Color::White),
    _currentState(MOVING),
    _target(ENTITY_NULL),
    _vertexArray(sf::Quads, 4)
{
    _applyArchetype(variant);
    _currentAnimation = _moveAnimation;
    _time = getRandUnder(100.0f);
    _type = EntityTypes::ZOMBIE;
}

void Zombie::_applyArchetype(ZombieVariant variant)
{
    _variant = variant;
    switch (variant)
    {
        case ZombieVariant::SMALL_RUNNER:
            _sizeScale       = getRandFloat(0.70f, 0.80f);
            _life            = getRandFloat(48.0f, 62.0f);
            _speed           = getRandFloat(142.0f, 168.0f);
            _turnSpeed       = 7.2f;
            _dmg             = 6.0f;
            _animRate        = 1.45f;
            _knockbackResist = 1.25f; // lighter -> pushed more by bullets
            _attackRange     = 36.0f;
            _flankStrength   = getRandFloat(0.32f, 0.58f);
            _clothTint       = pickRunnerTint();
            break;

        case ZombieVariant::STALKER:
            _sizeScale       = getRandFloat(0.88f, 0.96f);
            _life            = getRandFloat(78.0f, 95.0f);
            _speed           = getRandFloat(126.0f, 144.0f);
            _turnSpeed       = 6.2f;
            _dmg             = 10.0f;
            _animRate        = 1.25f;
            _knockbackResist = 1.0f;
            _attackRange     = 42.0f;
            _flankStrength   = getRandFloat(0.40f, 0.65f);
            _clothTint       = sf::Color(228, 162, 158); // bloodied worn clothing
            break;

        case ZombieVariant::HEAVY_WORKER:
            _sizeScale       = getRandFloat(1.08f, 1.16f);
            _life            = getRandFloat(165.0f, 195.0f);
            _speed           = getRandFloat(82.0f, 96.0f);
            _turnSpeed       = 4.0f;
            _dmg             = 12.0f;
            _animRate        = 0.88f;
            _knockbackResist = 0.55f;
            _attackRange     = 46.0f;
            _flankStrength   = getRandFloat(0.10f, 0.24f);
            _clothTint       = pickWorkerTint();
            break;

        case ZombieVariant::BRUTE:
            _sizeScale       = getRandFloat(1.26f, 1.38f);
            _life            = getRandFloat(250.0f, 300.0f);
            _speed           = getRandFloat(72.0f, 84.0f);
            _turnSpeed       = 3.4f;
            _dmg             = 18.0f;
            _animRate        = 0.78f;
            _knockbackResist = 0.30f;
            _attackRange     = 52.0f;
            _flankStrength   = getRandFloat(0.05f, 0.16f);
            _clothTint       = pickBruteTint();
            break;

        case ZombieVariant::WALKER:
        default:
            _sizeScale       = getRandFloat(0.92f, 1.04f);
            _life            = getRandFloat(85.0f, 108.0f);
            _speed           = getRandFloat(96.0f, 118.0f);
            _turnSpeed       = 5.0f;
            _dmg             = 8.0f;
            _animRate        = 1.0f;
            _knockbackResist = 0.95f;
            _attackRange     = 42.0f;
            _flankStrength   = getRandFloat(0.15f, 0.35f);
            _clothTint       = pickWalkerTint();
            break;
    }
}

Zombie::~Zombie()
{
}

void Zombie::kill(GameWorld* world)
{
    world->removeBody(m_bodyID);
    this->remove();
}

void Zombie::setTarget(EntityID target)
{
    if (_currentState == IDLE)
        _currentState = MOVING;
    _target = target;
}

void Zombie::update(GameWorld& world)
{
    m_coord = getBodyCoord();
    _time += DT * _animRate;

    if (_staggerTimer > 0.0f)
        _staggerTimer = std::max(0.0f, _staggerTimer - DT);

    if (_hitFlashTimer > 0.0f)
        _hitFlashTimer = std::max(0.0f, _hitFlashTimer - DT * 6.0f);

    // Periodically re-evaluate closest target (player OR allied bots!)
    _retargetTimer -= DT;
    if (_retargetTimer <= 0.0f || _target == ENTITY_NULL)
    {
        _retargetTimer = getRandFloat(0.35f, 0.55f);
        _getTarget(world, true);
    }

    if (_target != ENTITY_NULL)
    {
        WorldEntity* target = world.getEntityByID(_target);

        if (!target || target->isDying() || target->isDone())
        {
            _target = ENTITY_NULL;
            move(0.0f, 0.0f);
        }
        else
        {
            float dx = target->getCoord().x - m_coord.x;
            float dy = target->getCoord().y - m_coord.y;
            float dist = std::sqrt(dx * dx + dy * dy);

            if (dist > 0.001f)
            {
                float directAngle = std::atan2(dy, dx);
                float desiredAngle = directAngle;

                // Tactical flanking at mid-range so hordes spread out & surround
                if (dist > 95.0f && dist < 440.0f)
                {
                    float flankFactor = std::min(1.0f, (dist - 95.0f) / 180.0f);
                    desiredAngle += _flankSign * _flankStrength * flankFactor;
                }

                // Soft local separation from crowded neighbors so zombies don't stack in a single line
                GridCell* cell = world.getBodiesAt(m_coord);
                if (cell && dist > _attackRange * 1.15f)
                {
                    float sepX = 0.0f;
                    float sepY = 0.0f;
                    int checked = 0;
                    for (int i = cell->_maxIndex; i-- && checked < 6; )
                    {
                        U2DBody_ptr otherBody = GameWorld::getBodyByID(cell->_bodiesID[i]);
                        if (!otherBody || otherBody == m_thisBody())
                            continue;
                        WorldEntity* other = otherBody->getEntity();
                        if (!other || other->getType() != EntityTypes::ZOMBIE)
                            continue;

                        float ox = m_coord.x - other->getCoord().x;
                        float oy = m_coord.y - other->getCoord().y;
                        float d2 = ox * ox + oy * oy;
                        float minSep = 36.0f * _sizeScale;
                        if (d2 > 1.0f && d2 < minSep * minSep)
                        {
                            float d = std::sqrt(d2);
                            float push = (minSep - d) / minSep;
                            sepX += (ox / d) * push;
                            sepY += (oy / d) * push;
                            ++checked;
                        }
                    }

                    if (sepX != 0.0f || sepY != 0.0f)
                    {
                        float steerX = std::cos(desiredAngle) + sepX * 0.65f;
                        float steerY = std::sin(desiredAngle) + sepY * 0.65f;
                        desiredAngle = std::atan2(steerY, steerX);
                    }
                }

                // Smooth shortest-angle turning
                float angleDiff = wrapAngle(desiredAngle - _angle);
                float maxTurn = _turnSpeed * DT;
                if (std::abs(angleDiff) <= maxTurn)
                    _angle = desiredAngle;
                else
                    _angle += (angleDiff > 0.0f ? maxTurn : -maxTurn);

                if (_currentState == MOVING)
                {
                    // Enter melee attack smoothly when within reach
                    if (dist <= _attackRange && std::abs(wrapAngle(directAngle - _angle)) < 0.85f)
                    {
                        _currentState = ATTACKING;
                        _currentAnimation = _attackAnimation;
                        _currentAnimation.resetTime(_time);
                        _damageDealtInSwing = false;
                        move(0.0f, 0.0f);
                    }
                    else if (_staggerTimer <= 0.0f)
                    {
                        // Move faster when aligned, slow slightly during tight turns
                        float alignment = std::max(0.35f, std::cos(angleDiff));
                        float moveSpeed = _speed * alignment;
                        move(moveSpeed * std::cos(_angle), moveSpeed * std::sin(_angle));
                    }
                }
                else if (_currentState == ATTACKING)
                {
                    // Keep facing the target while swiping
                    float faceDiff = wrapAngle(directAngle - _angle);
                    _angle += std::max(-maxTurn * 1.4f, std::min(maxTurn * 1.4f, faceDiff));
                    move(0.0f, 0.0f);

                    if (_currentAnimation.isDone())
                    {
                        if (!_damageDealtInSwing && dist < _attackRange * 1.45f)
                        {
                            target->addLife(-_dmg);
                            world.addEntity(ExplosionProvider::getBase(target->getCoord()));
                            _damageDealtInSwing = true;
                        }
                        _currentAnimation = _moveAnimation;
                        _currentState = MOVING;
                    }
                }
            }
        }
    }

    if (_life <= 0.0f && !_done)
    {
        world.addEntity(ExplosionProvider::getBig(m_coord, true));
        world.addEntity(ExplosionProvider::getBigFast(m_coord));
        world.addEntity(ExplosionProvider::getBase(m_coord));
        if (!_killCounted)
        {
            world.addKill();
            _killCounted = true;
        }
        _done = true;
    }
}

void Zombie::render()
{
    if (GameRender::isVisible(this))
    {
        const Vec2& coord = getBodyCoord();
        float x = coord.x;
        float y = coord.y;

        GraphicUtils::initQuad(_vertexArray, sf::Vector2f(288, 311), sf::Vector2f(144, 155), SCALE * 0.25f * _sizeScale);
        GraphicUtils::transform(_vertexArray, sf::Vector2f(x, y), _angle);

        _currentAnimation.applyOnQuad(_vertexArray, _time);

        // Apply realistic clothing/body tint + subtle pale hit flash
        sf::Color drawColor = _clothTint;
        if (_hitFlashTimer > 0.01f)
        {
            auto blend = [&](sf::Uint8 c, sf::Uint8 target) -> sf::Uint8 {
                return static_cast<sf::Uint8>(c + (target - c) * _hitFlashTimer * 0.55f);
            };
            drawColor.r = blend(drawColor.r, 255);
            drawColor.g = blend(drawColor.g, 195);
            drawColor.b = blend(drawColor.b, 195);
        }

        for (int i = 0; i < 4; ++i)
            _vertexArray[i].color = drawColor;

        GameRender::addQuad(_currentAnimation.getTexture(), _vertexArray, RenderLayer::RENDER);
        GameRender::addShadowCaster(coord, CELL_SIZE * _sizeScale);
        GraphicUtils::createEntityShadow(this, _sizeScale);
    }
}

void Zombie::initialize()
{
    _moveAnimation.setCenter(sf::Vector2f(90, 168));
    _moveTextureID = GameRender::registerTexture("data/textures/zombie/zombie_move.png");
    _attackTextureID = GameRender::registerTexture("data/textures/zombie/zombie_attack.png");

    _moveAnimation.setTextureID(_moveTextureID);
    _attackAnimation.setTextureID(_attackTextureID);
}

void Zombie::hit(WorldEntity* entity, GameWorld* gameWorld)
{
    if (!entity || _done)
        return;

    switch (entity->getType())
    {
        case EntityTypes::BULLET:
        {
            Bullet* bullet = static_cast<Bullet*>(entity);
            const Vec2& pos(bullet->getCoord());
            float bulletAngle = bullet->getAngle();

            Vec2 knock = bullet->getImpactForce() * _knockbackResist;
            m_thisBody()->accelerate2D(knock);
            addLife(-bullet->getDamage());

            // Realistic bullet hit stagger (heavier zombies shrug off light hits better)
            _staggerTimer = std::max(_staggerTimer, 0.08f * _knockbackResist);
            _hitFlashTimer = 1.0f;

            if (GameRender::isVisible(this))
            {
                SoundPlayer::playSFX(SynthSFX::FLESH_HIT, 28.0f, getRandFloat(0.88f, 1.15f));
                gameWorld->addEntity(ExplosionProvider::getBase(pos));
                if (bullet->getDistance() < 130.0f)
                {
                    gameWorld->addEntity(ExplosionProvider::getClose(pos, bulletAngle));
                    gameWorld->addEntity(Guts::add(pos, bullet->getV() * 25.0f));
                }

                if (bullet->getPenetration() >= 0)
                {
                    gameWorld->addEntity(ExplosionProvider::getThrough(pos, bulletAngle, true));
                    gameWorld->addEntity(ExplosionProvider::getBigThrough(pos, bulletAngle));
                    gameWorld->addEntity(ExplosionProvider::getHit(pos, bulletAngle, true));
                }
                else
                {
                    gameWorld->addEntity(ExplosionProvider::getHit(pos, bulletAngle + PI, true));
                }
            }
            break;
        }
        case EntityTypes::HUNTER:
        {
            // Immediately switch to whoever bumped into us (player OR bot!) and attack
            if (!entity->isDying() && !entity->isDone())
            {
                _target = entity->getID();
            }
            if (_currentState != ATTACKING)
            {
                _currentState = ATTACKING;
                _currentAnimation = _attackAnimation;
                _currentAnimation.resetTime(_time);
                _damageDealtInSwing = false;
            }
            break;
        }
        default:
            break;
    }
}

void Zombie::initPhysics(GameWorld* world)
{
    U_2DBody* body = m_initBody(world);
    body->setRadius(CELL_SIZE * 0.5f * _sizeScale);
    body->setMass(_sizeScale * _sizeScale);
}

void Zombie::_getTarget(GameWorld& world, bool allowSwitch)
{
    EntityID bestTarget = ENTITY_NULL;
    float bestScore = -1.0f;

    auto consider = [&](WorldEntity* candidate)
    {
        if (!candidate || candidate->isDying() || candidate->isDone())
            return;

        Vec2 v(candidate->getCoord(), m_coord);
        float dist2 = v.getNorm2();
        // Slight hysteresis so zombies don't jitter between two equidistant targets
        float score = (allowSwitch && candidate->getID() == _target) ? (dist2 * 0.78f) : dist2;

        if (score < bestScore || bestScore < 0.0f)
        {
            bestScore = score;
            bestTarget = candidate->getID();
        }
    };

    Hunter* hunter = nullptr;
    while (Hunter::getNext(hunter))
        consider(hunter);

    Bot* bot = nullptr;
    while (Bot::getNext(bot))
        consider(bot);

    if (bestTarget != ENTITY_NULL)
    {
        setTarget(bestTarget);
    }
}
