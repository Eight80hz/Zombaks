#include "Weapons/AK.hpp"
#include "System/GameRender.hpp"
#include "System/GameWorld.hpp"
#include "System/Utils.hpp"
#include "Props/Props.hpp"
#include "System/SoundPlayer.hpp"

#include <cmath>

std::vector<size_t> AK::m_shootSounds;

AK::AK()
{
    _name                   = "AK-47";
    _magazineSize           = 30;
    _currentAmmo            = 30;
    _totalAmmo              = 999999;
    _damage                 = 29.0f;
    _recoil                 = 0.0f;
    _recoilDecay            = 2.8f;
    _baseSpread             = 0.010f;
    _recoilSpread           = 0.078f;
    _moveSpread             = 0.032f;
    _recoilKick             = 1.7f;
    _reloadCooldown         = 1.55f;
    _tacticalReloadCooldown = 1.25f;
    _effectiveRange         = 480.0f;
    _shellByShellReload     = false;

    m_fireCooldown = Cooldown(0.098f);

    _shootAnimation = Animation(3, 1, 312, 206, 3, 38);
    _shootAnimation.setTextureID(_shootTextureID);
    _shootAnimation.setCenter(sf::Vector2f(96, 120));

    _moveAnimation = Animation(3, 7, 313, 206, 20, 36);
    _moveAnimation.setTextureID(_moveTextureID);
    _moveAnimation.setCenter(sf::Vector2f(96, 120));

    _idleAnimation = Animation(3, 7, 313, 207, 20, 12);
    _idleAnimation.setTextureID(_idleTextureID);
    _idleAnimation.setCenter(sf::Vector2f(96, 120));

    _reloadAnimation = Animation(3, 7, 322, 217, 20, 15);
    _reloadAnimation.setTextureID(_reloadTextureID);
    _reloadAnimation.setCenter(sf::Vector2f(102, 122));

    _bulletOut = Vec2(34.0f, 8.0f);
    _fireOut   = Vec2(48.0f, 8.0f);
    _shellsOut = Vec2(14.0f, 6.0f);
}

bool AK::fire(GameWorld* world, WorldEntity* entity, const Vec2* targetPos)
{
    if (!isReady())
        return false;

    --_currentAmmo;
    m_fireCooldown.reset();

    if (!m_shootSounds.empty() && GameRender::isVisible(entity))
    {
        float pitch = getRandFloat(0.94f, 1.06f);
        SoundPlayer::playInstanceOf(m_shootSounds[getRandInt(0, static_cast<int>(m_shootSounds.size()) - 1)], 52.0f, pitch);
    }

    float entityAngle = entity->getAngle();
    Vec2  entityPos   = entity->getCoord();
    Vec2  bulletOut   = transformVec(_bulletOut, entityAngle, entityPos);

    float aimAngle = computeAimAngle(entity, bulletOut, targetPos);
    float spread = getSpreadAngle();
    float bulletOffset = getRandomAngle(-spread, spread);

    Bullet* newBullet = Bullet::add(bulletOffset, 44.0f, _damage, 1);
    newBullet->setImpactForce(6.5f);
    newBullet->init(bulletOut, aimAngle);
    world->addEntity(newBullet);

    _recoil = std::min(1.0f, _recoil + 0.17f);

    if (GameRender::isVisible(entity))
    {
        Vec2 fireOut   = transformVec(_fireOut, entityAngle, entityPos);
        Vec2 shellsOut = transformVec(_shellsOut, entityAngle, entityPos);

        Vec2 bulletVel(newBullet->getV());
        float v = getRandFloat(0.05f, 0.11f);
        world->addEntity(Smoke::add(fireOut, bulletVel * v, 0.015f, 34.0f));

        world->addEntity(Fire::add(fireOut, entityAngle - PIS2, 0.85f));
        world->addEntity(Fire::add(fireOut, entityAngle, 0.45f));
        world->addEntity(Fire::add(fireOut, entityAngle + PI, 0.45f));

        Vec2 shellVec(-bulletVel.y * 0.18f + getRandFloat(-2.5f, 2.5f),
                       bulletVel.x * 0.18f + getRandFloat(-2.5f, 2.5f));
        BulletShell* bulletShell = BulletShell::newEntity(shellsOut, shellVec, entityAngle - PIS2,
                                                          sf::Color(242, 212, 132), 1.0f);
        world->addEntity(bulletShell);
        world->addEntity(Smoke::add(shellsOut, shellVec * 0.22f, 0.04f, 11.0f));
    }

    return true;
}

void AK::init()
{
    _shootTextureID  = GameRender::registerTexture("data/textures/hunter/hunter_shoot.png");
    _moveTextureID   = GameRender::registerTexture("data/textures/hunter/hunter_move.png");
    _idleTextureID   = GameRender::registerTexture("data/textures/hunter/hunter_idle.png");
    _reloadTextureID = GameRender::registerTexture("data/textures/hunter/hunter_rifle_reload.png");

    m_shootSounds.clear();
    m_shootSounds.push_back(SoundPlayer::registerSound("data/fire1.wav"));
    m_shootSounds.push_back(SoundPlayer::registerSound("data/fire2.wav"));
    m_shootSounds.push_back(SoundPlayer::registerSound("data/fire3.wav"));
}
