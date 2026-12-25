#include "Weapons/Pistol.hpp"
#include "System/GameRender.hpp"
#include "System/GameWorld.hpp"
#include "System/SoundPlayer.hpp"
#include "System/Utils.hpp"
#include "Props/Props.hpp"

Pistol::Pistol()
{
    _name                   = "PISTOL";
    _magazineSize           = 15;
    _currentAmmo            = 15;
    _totalAmmo              = 999999;
    _damage                 = 44.0f;
    _recoil                 = 0.0f;
    _recoilDecay            = 3.6f;
    _baseSpread             = 0.005f;
    _recoilSpread           = 0.032f;
    _moveSpread             = 0.012f; // agile & accurate on the move
    _recoilKick             = 1.8f;
    _reloadCooldown         = 1.05f;
    _tacticalReloadCooldown = 0.85f;
    _effectiveRange         = 400.0f;
    _shellByShellReload     = false;

    m_fireCooldown = Cooldown(0.16f);

    _shootAnimation = Animation(3, 1, 255, 215, 3, 35);
    _shootAnimation.setTextureID(_shootTextureID);
    _shootAnimation.setCenter(sf::Vector2f(101, 120));

    _moveAnimation = Animation(7, 3, 258, 220, 20, 36);
    _moveAnimation.setTextureID(_moveTextureID);
    _moveAnimation.setCenter(sf::Vector2f(101, 120));

    _idleAnimation = Animation(4, 5, 253, 216, 20, 14);
    _idleAnimation.setTextureID(_idleTextureID);
    _idleAnimation.setCenter(sf::Vector2f(95, 120));

    _reloadAnimation = Animation(4, 5, 253, 216, 20, 22);
    _reloadAnimation.setTextureID(_reloadTextureID);
    _reloadAnimation.setCenter(sf::Vector2f(95, 120));

    _releasedTrigger = true;
    _bulletOut = Vec2(28.0f, 9.0f);
    _fireOut   = Vec2(38.0f, 9.0f);
    _shellsOut = Vec2(12.0f, 7.0f);
}

bool Pistol::fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos)
{
    if (!isReady() || !_releasedTrigger)
        return false;

    --_currentAmmo;
    m_fireCooldown.reset();
    _releasedTrigger = false;

    if (GameRender::isVisible(entity))
    {
        SoundPlayer::playInstanceOf(_shootSoundID, 56.0f, getRandFloat(1.32f, 1.44f));
    }

    float entityAngle = entity->getAngle();
    Vec2  entityPos   = entity->getCoord();
    Vec2  bulletOut   = transformVec(_bulletOut, entityAngle, entityPos);

    float aimAngle = computeAimAngle(entity, bulletOut, targetPos);
    float spread = getSpreadAngle();
    float bulletOffset = getRandomAngle(-spread, spread);

    Bullet* newBullet = Bullet::add(bulletOffset, 47.0f, _damage, 1);
    newBullet->setImpactForce(7.5f);
    newBullet->init(bulletOut, aimAngle);
    world->addEntity(newBullet);

    _recoil = std::min(1.0f, _recoil + 0.22f);

    if (GameRender::isVisible(entity))
    {
        Vec2 fireOut   = transformVec(_fireOut, entityAngle, entityPos);
        Vec2 shellsOut = transformVec(_shellsOut, entityAngle, entityPos);

        Vec2 bulletVel(newBullet->getV());
        world->addEntity(Smoke::add(fireOut, bulletVel * 0.05f, 0.03f, 24.0f));
        world->addEntity(Fire::add(fireOut, entityAngle - PIS2, 0.65f));

        Vec2 shellVec(-bulletVel.y * 0.14f + getRandFloat(-2.0f, 2.0f),
                       bulletVel.x * 0.14f + getRandFloat(-2.0f, 2.0f));
        world->addEntity(BulletShell::newEntity(shellsOut, shellVec, entityAngle - PIS2,
                                                sf::Color(242, 216, 138), 0.85f));
    }

    return true;
}

void Pistol::init()
{
    _shootTextureID  = GameRender::registerTexture("data/textures/hunter/hunter_gun_shoot.png");
    _moveTextureID   = GameRender::registerTexture("data/textures/hunter/hunter_gun_move.png");
    _idleTextureID   = GameRender::registerTexture("data/textures/hunter/hunter_gun_idle.png");
    _reloadTextureID = _idleTextureID;

    _shootSoundID = SoundPlayer::registerSound("data/fire2.wav");
}
