#include "HunterBase.hpp"
#include "System/Config.hpp"
#include "System/GameWorld.hpp"
#include "System/SoundPlayer.hpp"
#include "System/Utils.hpp"

#include <cmath>
#include <algorithm>

uint64_t HunterBase::_feetTextureID = 0;
std::vector<uint64_t> HunterBase::_stepSounds;
Animation HunterBase::_feetAnimation = Animation(5, 4, 172, 124, 20, 26);

HunterBase::HunterBase() :
    WorldEntity(0, 0, 0),
    _currentWeapon(nullptr),
    _weaponRank(0),
    _releasedWeaponSwap(true),
    _clicking(false),
    _isPlayer(false),
    _maxLife(100.0f),
    _stamina(100.0f),
    _staminaExhausted(false),
    _angleTarget(0.0f),
    _feetAngle(0.0f),
    _reloadTimer(0.0f),
    _reloadDuration(1.0f),
    _shootAnimTimer(0.0f),
    _damageFlash(0.0f),
    _invulnTimer(0.0f),
    _state(HunterState::IDLE),
    _lastState(HunterState::IDLE),
    _vertexArray(sf::Quads, 4),
    _shootLight(nullptr),
    _flashlight(nullptr),
    _littleLight(nullptr),
    _feetTime(0.0f)
{
    _life = 100.0f;
    _speed = 245.0f;
    _type = EntityTypes::HUNTER;
}

HunterBase::HunterBase(float x, float y) :
    WorldEntity(x, y, 0),
    _currentWeapon(nullptr),
    _weaponRank(0),
    _releasedWeaponSwap(true),
    _clicking(false),
    _isPlayer(false),
    _maxLife(100.0f),
    _stamina(100.0f),
    _staminaExhausted(false),
    _angleTarget(0.0f),
    _feetAngle(0.0f),
    _reloadTimer(0.0f),
    _reloadDuration(1.0f),
    _shootAnimTimer(0.0f),
    _damageFlash(0.0f),
    _invulnTimer(0.0f),
    _state(HunterState::IDLE),
    _lastState(HunterState::IDLE),
    _vertexArray(sf::Quads, 4),
    _shootLight(nullptr),
    _flashlight(nullptr),
    _littleLight(nullptr),
    _feetTime(0.0f)
{
    _life = 100.0f;
    _speed = 245.0f;
    _time = 0.0f;

    _weapons.push_back(new AK);
    _weapons.push_back(new Shotgun);
    _weapons.push_back(new Pistol);

    _weaponRank = 0;
    _currentWeapon = _weapons[_weaponRank];
    _currentAnimation = _currentWeapon->getIdleAnimation();

    _type = EntityTypes::HUNTER;
    _stepCooldown.setDelay(0.36f);
}

HunterBase::~HunterBase()
{
    clearWeapons();
}

void HunterBase::clearWeapons()
{
    for (Weapon* w : _weapons)
        delete w;
    _weapons.clear();
    _currentWeapon = nullptr;
}

void HunterBase::clearLights()
{
    LightEngine& le = GameRender::getLightEngine();
    if (_shootLight)  { le.remove(_shootLight);  _shootLight = nullptr; }
    if (_flashlight)  { le.remove(_flashlight);  _flashlight = nullptr; }
    if (_littleLight) { le.remove(_littleLight); _littleLight = nullptr; }
}

void HunterBase::selectWeapon(int index)
{
    if (_weapons.empty())
        return;

    int count = static_cast<int>(_weapons.size());
    index = ((index % count) + count) % count;
    if (index == _weaponRank && _currentWeapon != nullptr)
        return;

    _weaponRank = index;
    _currentWeapon = _weapons[_weaponRank];
    _state = HunterState::IDLE;
    _reloadTimer = 0.0f;
    _shootAnimTimer = 0.0f;
    _currentWeapon->releaseTrigger();
    _changeAnimation(_currentWeapon->getIdleAnimation(), false);
}

void HunterBase::startReload(bool playAudio)
{
    if (!_currentWeapon || _state == RELOADING || !_currentWeapon->canReload())
        return;

    _state = RELOADING;
    _reloadDuration = _currentWeapon->getReloadDuration();
    _reloadTimer = _reloadDuration;
    _changeAnimation(_currentWeapon->getReloadAnimation(), false);

    if (playAudio && GameRender::isVisible(this))
    {
        float vol = _isPlayer ? 42.0f : 20.0f;
        if (_currentWeapon->isShellByShell())
            SoundPlayer::playSFX(SynthSFX::SHELL_LOAD, vol, getRandFloat(0.95f, 1.05f));
        else
            SoundPlayer::playSFX(SynthSFX::RELOAD_START, vol, getRandFloat(0.95f, 1.05f));
    }
}

void HunterBase::updateReload(bool playAudio)
{
    if (_state != RELOADING || !_currentWeapon)
        return;

    _reloadTimer -= DT;
    if (_reloadTimer > 0.0f)
        return;

    if (_currentWeapon->isShellByShell())
    {
        _currentWeapon->reloadOneShell();
        if (_currentWeapon->canReload())
        {
            // Continue loading next shell into shotgun tube
            _reloadDuration = _currentWeapon->getReloadDuration();
            _reloadTimer = _reloadDuration;
            _changeAnimation(_currentWeapon->getReloadAnimation(), false);
            if (playAudio && GameRender::isVisible(this))
                SoundPlayer::playSFX(SynthSFX::SHELL_LOAD, _isPlayer ? 40.0f : 18.0f, getRandFloat(0.95f, 1.08f));
        }
        else
        {
            _state = IDLE;
            _reloadTimer = 0.0f;
            if (playAudio && GameRender::isVisible(this))
                SoundPlayer::playSFX(SynthSFX::RELOAD_FINISH, _isPlayer ? 45.0f : 20.0f, 0.85f);
        }
    }
    else
    {
        _currentWeapon->reload();
        _state = IDLE;
        _reloadTimer = 0.0f;
        if (playAudio && GameRender::isVisible(this))
            SoundPlayer::playSFX(SynthSFX::RELOAD_FINISH, _isPlayer ? 45.0f : 20.0f, getRandFloat(0.96f, 1.06f));
    }
}

float HunterBase::getReloadProgress() const
{
    if (_state != RELOADING || !_currentWeapon || _reloadDuration <= 0.001f)
        return 0.0f;

    if (_currentWeapon->isShellByShell())
    {
        float mag = static_cast<float>(_currentWeapon->getMagazineSize());
        float cur = static_cast<float>(_currentWeapon->getCurrentAmmo());
        float shellFrac = 1.0f - std::max(0.0f, _reloadTimer / _reloadDuration);
        return std::max(0.0f, std::min(1.0f, (cur + shellFrac) / mag));
    }

    return std::max(0.0f, std::min(1.0f, 1.0f - (_reloadTimer / _reloadDuration)));
}

void HunterBase::addLife(float life)
{
    if (life < 0.0f)
    {
        if (_invulnTimer > 0.0f)
            return;
        _invulnTimer = 0.28f;
        _damageFlash = 1.0f;
        if (_isPlayer)
            GameRender::addScreenShake(4.0f);
    }
    _life = std::max(0.0f, std::min(_maxLife, _life + life));
}

void HunterBase::init()
{
    _feetTextureID = GameRender::registerTexture("data/textures/hunter/hunter_walk.png");
    _feetAnimation.setTextureID(_feetTextureID);
    _feetAnimation.setCenter(sf::Vector2f(76, 62));

    _stepSounds.resize(5);
    _stepSounds[0] = SoundPlayer::registerSound("data/Sounds/step1.wav");
    _stepSounds[1] = SoundPlayer::registerSound("data/Sounds/step2.wav");
    _stepSounds[2] = SoundPlayer::registerSound("data/Sounds/step3.wav");
    _stepSounds[3] = SoundPlayer::registerSound("data/Sounds/step4.wav");
    _stepSounds[4] = SoundPlayer::registerSound("data/Sounds/step5.wav");
}

void HunterBase::update(GameWorld& world)
{
    if (_invulnTimer > 0.0f)
        _invulnTimer = std::max(0.0f, _invulnTimer - DT);

    if (_damageFlash > 0.0f)
        _damageFlash = std::max(0.0f, _damageFlash - DT * 3.2f);
}

void HunterBase::render()
{
    if (!_currentWeapon)
        return;

    sf::Vector2f spriteSize(_currentAnimation.getSpriteSize());
    sf::Vector2f feetSpriteSize(_feetAnimation.getSpriteSize());

    const Vec2& coord = getBodyCoord();
    float x = coord.x;
    float y = coord.y;

    sf::Color tint = _isPlayer ? sf::Color::White : sf::Color(195, 222, 242);
    if (_damageFlash > 0.1f && !_isPlayer)
        tint = sf::Color(240, 145, 145);

    GraphicUtils::initQuad(_vertexArray, feetSpriteSize, _feetAnimation.getSpriteCenter(), SCALE * 0.3f);
    GraphicUtils::transform(_vertexArray, sf::Vector2f(x, y), _feetAngle);
    _feetAnimation.applyOnQuad(_vertexArray, _feetTime);
    for (int i = 0; i < 4; ++i) _vertexArray[i].color = tint;
    GameRender::addQuad(_feetAnimation.getTexture(), _vertexArray, RenderLayer::RENDER);

    GraphicUtils::initQuad(_vertexArray, spriteSize, _currentAnimation.getSpriteCenter(), SCALE * 0.26f);
    GraphicUtils::transform(_vertexArray, sf::Vector2f(x, y), _angle);
    _currentAnimation.applyOnQuad(_vertexArray, _time);
    for (int i = 0; i < 4; ++i) _vertexArray[i].color = tint;
    GameRender::addQuad(_currentAnimation.getTexture(), _vertexArray, RenderLayer::RENDER);

    GameRender::addShadowCaster(coord, CELL_SIZE);
    GraphicUtils::createEntityShadow(this, 1.0f);
}

void HunterBase::_changeState(HunterState state)
{
    if (_state != RELOADING)
    {
        _lastState = _state;
        _state = state;
    }
}

void HunterBase::_changeAnimation(Animation& anim, bool wait)
{
    if (_currentAnimation.isDone() || !wait)
    {
        _currentAnimation = anim;
        _time = 0.0f;
    }
}

void HunterBase::initPhysics(GameWorld* world)
{
    m_initBody(world);
}

void HunterBase::hit(WorldEntity* entity, GameWorld* gameWorld)
{
}
