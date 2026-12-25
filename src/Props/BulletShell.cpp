#include "Props/BulletShell.hpp"
#include "System/GameRender.hpp"
#include "System/GameWorld.hpp"
#include "System/Utils.hpp"

size_t BulletShell::_textureID = 0;

BulletShell::BulletShell() :
    StandardEntity(),
    _ratio(0.0f),
    _angularVelocity(0.0f),
    _sizeScale(1.0f),
    _tint(sf::Color::White),
    _isDone(true),
    _b2(0),
    _constraint(nullptr),
    _vertexArray(sf::Quads, 4)
{
}

BulletShell::BulletShell(const Vec2& pos, const Vec2& velocity, float angle, sf::Color tint, float sizeScale) :
    StandardEntity(pos.x, pos.y, angle),
    _angularVelocity(0.2f),
    _sizeScale(sizeScale),
    _velocity(velocity),
    _tint(tint),
    _isDone(false),
    _b2(0),
    _constraint(nullptr),
    _vertexArray(sf::Quads, 4)
{
    if (BulletShell::getObjectsCount() > 250)
        _ratio = 0.45f;
    else
        _ratio = getRandFloat(1.0f, 3.5f);

    _type = EntityTypes::PROPS;
}

void BulletShell::kill(GameWorld* world)
{
    world->removeBody(m_bodyID);
    world->removeBody(_b2);
    world->removeConstraint(_constraint);
    this->remove();
}

void BulletShell::update(GameWorld& world)
{
    _ratio -= DT;
    _isDone = _ratio < 0.0f;
    m_coord = getBodyCoord();
}

void BulletShell::render()
{
    sf::Vector2f pos(m_coord.x, m_coord.y);
    U_2DBody* b1 = m_thisBody();
    U_2DBody* b2 = GameWorld::getBodyByID(_b2);
    if (!b1 || !b2)
        return;

    GraphicUtils::initQuad(_vertexArray, sf::Vector2f(75, 351), sf::Vector2f(37, 175), 0.02f * _sizeScale);
    GraphicUtils::transform(_vertexArray, pos, b2->getAngle(b1) + PIS2);

    _vertexArray[0].texCoords = sf::Vector2f(0 , 0);
    _vertexArray[1].texCoords = sf::Vector2f(75, 0);
    _vertexArray[2].texCoords = sf::Vector2f(75, 350);
    _vertexArray[3].texCoords = sf::Vector2f(0 , 350);

    for (int i = 0; i < 4; ++i)
        _vertexArray[i].color = _tint;

    if (!_isDone)
        GameRender::addQuad(_textureID, _vertexArray, RenderLayer::RENDER);
    else
        GameRender::addQuad(_textureID, _vertexArray, RenderLayer::GROUND);
}

void BulletShell::init()
{
    _textureID = GameRender::registerTexture("data/textures/shell.png");
}

void BulletShell::initPhysics(GameWorld* world)
{
    U_2DBody* body = m_initBody(world);
    body->setMass(0.01f);
    body->stop();
    body->setRadius(1.5f);
    body->accelerate2D(_velocity * 200.0f);

    _b2 = world->addBody();
    U_2DBody* body2 = world->getBodyByID(_b2);
    body2->setEntity(this);
    body2->setPosition(m_coord.x, m_coord.y + 2.0f);
    body2->stop();
    body2->setMass(0.01f);
    body2->setRadius(1.5f);

    _constraint = world->addConstraint(_b2, m_bodyID, 3.0f);
}
