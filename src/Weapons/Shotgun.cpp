#include "Weapons/Shotgun.hpp"
#include "System/GameRender.hpp"
#include "System/GameWorld.hpp"
#include "System/SoundPlayer.hpp"
#include "System/Utils.hpp"
#include "Props/Props.hpp"

Shotgun::Shotgun()
{
    _name                   = "SHOTGUN";
    _magazineSize           = 6;
    _currentAmmo            = 6;
    _totalAmmo              = 999999;
    _damage                 = 26.0f;
    _recoil                 = 0.0f;
    _recoilDecay            = 1.6f;
    _baseSpread             = 0.115f;
    _recoilSpread           = 0.075f;
    _moveSpread             = 0.028f;
    _recoilKick             = 5.8f;
    _reloadCooldown         = 0.42f; // per shell (shell-by-shell tube reload)
    _tacticalReloadCooldown = 0.42f;
    _effectiveRange         = 290.0f;
    _shellByShellReload     = true;

    m_fireCooldown = Cooldown(0.68f);

    _shootAnimation = Animation(3, 1, 312, 206, 3, 18);
    _shootAnimation.setTextureID(_shootTextureID);
    _shootAnimation.setCenter(sf::Vector2f(96, 120));

    _moveAnimation = Animation(3, 7, 313, 206, 20, 36);
    _moveAnimation.setTextureID(_moveTextureID);
    _moveAnimation.setCenter(sf::Vector2f(96, 120));

    _idleAnimation = Animation(3, 7, 313, 207, 20, 12);
    _idleAnimation.setTextureID(_idleTextureID);
    _idleAnimation.setCenter(sf::Vector2f(96, 120));

    _reloadAnimation = Animation(3, 7, 322, 217, 20, 16);
    _reloadAnimation.setTextureID(_reloadTextureID);
    _reloadAnimation.setCenter(sf::Vector2f(102, 122));

    _bulletOut = Vec2(36.0f, 8.0f);
    _fireOut   = Vec2(50.0f, 8.0f);
    _shellsOut = Vec2(14.0f, 6.0f);
}

bool Shotgun::fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos)
{
    if (!isReady())
        return false;

    --_currentAmmo;
    m_fireCooldown.reset();

    if (GameRender::isVisible(entity))
    {
        SoundPlayer::playInstanceOf(_shootSoundID, 84.0f, getRandFloat(0.62f, 0.70f));
    }

    float entityAngle = entity->getAngle();
    Vec2  entityPos   = entity->getCoord();
    Vec2  bulletOut   = transformVec(_bulletOut, entityAngle, entityPos);
    Vec2  fireOut     = transformVec(_fireOut, entityAngle, entityPos);
    Vec2  shellsOut   = transformVec(_shellsOut, entityAngle, entityPos);

    float aimAngle = computeAimAngle(entity, bulletOut, targetPos);
    const int pelletCount = 8;
    const float spread = getSpreadAngle();

    Vec2 avgVel(0.0f, 0.0f);
    for (int i = 0; i < pelletCount; ++i)
    {
        float pelletAngle = getRandomAngle(-spread, spread);
        float speed = getRandFloat(34.0f, 42.0f);
        Bullet* newBullet = Bullet::add(pelletAngle, speed, _damage, 1);
        newBullet->setImpactForce(11.5f);
        newBullet->init(bulletOut, aimAngle);
        world->addEntity(newBullet);
        avgVel = avgVel + newBullet->getV();
    }

    _recoil = std::min(1.0f, _recoil + 0.62f);

    if (GameRender::isVisible(entity))
    {
        avgVel = avgVel * (1.0f / pelletCount);
        for (int i = 0; i < 3; ++i)
        {
            Vec2 smokeVel(avgVel.x * getRandFloat(0.04f, 0.12f) + getRandFloat(-1.6f, 1.6f),
                          avgVel.y * getRandFloat(0.04f, 0.12f) + getRandFloat(-1.6f, 1.6f));
            world->addEntity(Smoke::add(fireOut, smokeVel, 0.03f, 52.0f));
        }

        world->addEntity(Fire::add(fireOut, entityAngle - PIS2, 1.25f));
        world->addEntity(Fire::add(fireOut, entityAngle, 0.75f));
        world->addEntity(Fire::add(fireOut, entityAngle + PI, 0.75f));

        Vec2 shellVec(-avgVel.y * 0.16f + getRandFloat(-2.5f, 2.5f),
                       avgVel.x * 0.16f + getRandFloat(-2.5f, 2.5f));
        // Classic red 12-gauge shotgun hull
        world->addEntity(BulletShell::newEntity(shellsOut, shellVec, entityAngle - PIS2,
                                                sf::Color(215, 58, 52), 1.3f));
    }

    return true;
}

void Shotgun::init()
{
    _shootTextureID  = GameRender::registerTexture("data/textures/hunter/hunter_shotgun_shoot.png");
    _moveTextureID   = GameRender::registerTexture("data/textures/hunter/hunter_shotgun_move.png");
    _idleTextureID   = GameRender::registerTexture("data/textures/hunter/hunter_shotgun_idle.png");
    _reloadTextureID = GameRender::registerTexture("data/textures/hunter/hunter_rifle_reload.png");

    _shootSoundID = SoundPlayer::registerSound("data/fire1.wav");
}
