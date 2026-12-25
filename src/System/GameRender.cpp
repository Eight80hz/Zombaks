#include "System/GameRender.hpp"
#include "System/Config.hpp"
#include "System/Utils.hpp"

#include <iostream>
#include <cmath>
#include <algorithm>

GameRender* GameRender::s_instance = nullptr;
size_t      GameRender::_drawCalls = 0;

GameRender::GameRender() :
    _quality(1.0f),
    _zoom(1.35f),
    _ratio(1.35f),
    _shakeAmount(0.0f),
    _shakeOffset(0.0f, 0.0f),
    _nightBlend(0.0f),
    _targetNightBlend(0.0f),
    _groundTextureID(0)
{
}

GameRender* GameRender::getInstance()
{
    return s_instance;
}

void GameRender::initialize(size_t width, size_t height)
{
    if (!getInstance()) {
        s_instance = new GameRender;
    }

    GameRender& instance = *getInstance();
    instance._quality = 1.0f;
    instance._zoom    = 1.35f;
    instance._ratio   = instance._zoom / instance._quality;
    instance._shakeAmount = 0.0f;
    instance._shakeOffset = sf::Vector2f(0.0f, 0.0f);
    instance._nightBlend = 0.0f;
    instance._targetNightBlend = 0.0f;
    instance._logicalSize = sf::Vector2f(static_cast<float>(width), static_cast<float>(height));
    instance._focus = sf::Vector2f(MAP_SIZE * 0.5f, MAP_SIZE * 0.5f);
    instance._renderSize = sf::Vector2u(
        static_cast<uint32_t>(width * instance._quality),
        static_cast<uint32_t>(height * instance._quality)
    );

    float bx = instance._renderSize.x / (instance._quality * instance._zoom) * 0.5f;
    float by = instance._renderSize.y / (instance._quality * instance._zoom) * 0.5f;
    instance._baseOffset = sf::Vector2f(bx, by);

    instance._renderTexture.create(instance._renderSize.x, instance._renderSize.y);
    instance._blurTexture.create(instance._renderSize.x, instance._renderSize.y);
    instance._groundTexture.create(MAP_SIZE, MAP_SIZE);
    instance._groundTexture.clear(sf::Color(0, 0, 0, 0));

    instance._blur.init(instance._renderSize.x / 2, instance._renderSize.y / 2);
    instance._blur.setDownSizeFactor(2);
    instance._lightEngine.init(instance._renderSize.x, instance._renderSize.y);

    instance._vertices.resize(3);

    GraphicUtils::init();
}

void GameRender::resetScene()
{
    GameRender& instance = *getInstance();
    instance._groundTexture.clear(sf::Color(0, 0, 0, 0));
    instance._groundTexture.display();
    instance._lightEngine.clearDurableLights();
    instance._screenSpaceEntities.clear();
    instance._shakeAmount = 0.0f;
    instance._shakeOffset = sf::Vector2f(0.0f, 0.0f);
    for (std::vector<sf::VertexArray>& v : instance._vertices) {
        for (sf::VertexArray& va : v) va.clear();
    }
}

void GameRender::setFocus(const sf::Vector2f& focus)
{
    GameRender& instance = *getInstance();
    instance._focus = focus;
}

void GameRender::addScreenShake(float amount)
{
    GameRender& instance = *getInstance();
    instance._shakeAmount = std::min(14.0f, instance._shakeAmount + amount);
}

void GameRender::setNightMode(bool enabled, bool instant)
{
    GameRender& instance = *getInstance();
    instance._targetNightBlend = enabled ? 1.0f : 0.0f;
    if (instant)
        instance._nightBlend = instance._targetNightBlend;
}

void GameRender::updateDayNight(float dt)
{
    GameRender& instance = *getInstance();
    float speed = 0.34f; // Smooth ~3 second dusk / dawn transition
    if (instance._nightBlend < instance._targetNightBlend)
        instance._nightBlend = std::min(instance._targetNightBlend, instance._nightBlend + dt * speed);
    else if (instance._nightBlend > instance._targetNightBlend)
        instance._nightBlend = std::max(instance._targetNightBlend, instance._nightBlend - dt * speed);

    // Smooth ambient interpolation: White (day) -> Deep blue-indigo (night)
    float t = instance._nightBlend;
    sf::Uint8 r = static_cast<sf::Uint8>(255.0f + (18.0f - 255.0f) * t);
    sf::Uint8 g = static_cast<sf::Uint8>(255.0f + (22.0f - 255.0f) * t);
    sf::Uint8 b = static_cast<sf::Uint8>(255.0f + (40.0f - 255.0f) * t);
    instance._lightEngine.setAmbientColor(sf::Color(r, g, b));
}

bool GameRender::isNightMode()
{
    return getInstance()->_targetNightBlend > 0.5f;
}

float GameRender::getNightBlend()
{
    return getInstance()->_nightBlend;
}

Vec2 GameRender::screenToWorld(const sf::Vector2i& pixelPos, const sf::RenderWindow& window)
{
    GameRender& instance = *getInstance();
    sf::Vector2f viewPos = window.mapPixelToCoords(pixelPos);
    float wx = instance._focus.x + (viewPos.x - instance._logicalSize.x * 0.5f) / instance._zoom;
    float wy = instance._focus.y + (viewPos.y - instance._logicalSize.y * 0.5f) / instance._zoom;
    return Vec2(wx, wy);
}

sf::Vector2f GameRender::worldToView(const Vec2& worldPos)
{
    GameRender& instance = *getInstance();
    float vx = instance._logicalSize.x * 0.5f + instance._zoom * (worldPos.x - (instance._focus.x + instance._shakeOffset.x));
    float vy = instance._logicalSize.y * 0.5f + instance._zoom * (worldPos.y - (instance._focus.y + instance._shakeOffset.y));
    return sf::Vector2f(vx, vy);
}

void GameRender::clear()
{
    GameRender& instance = *getInstance();
    instance._drawCalls = 0;

    if (instance._shakeAmount > 0.05f)
    {
        float angle = getRandFloat(0.0f, PI2);
        instance._shakeOffset.x = std::cos(angle) * instance._shakeAmount;
        instance._shakeOffset.y = std::sin(angle) * instance._shakeAmount;
        instance._shakeAmount *= 0.80f;
    }
    else
    {
        instance._shakeAmount = 0.0f;
        instance._shakeOffset = sf::Vector2f(0.0f, 0.0f);
    }

    for (std::vector<sf::VertexArray>& v : instance._vertices) {
        for (sf::VertexArray& va : v) va.clear();
    }

    instance._renderTexture.clear(sf::Color(14, 16, 20));
    if (instance._groundQuad.getVertexCount() > 0 && instance._groundTextureID < instance._textures.size())
    {
        renderVertexArray(instance._groundQuad, instance._renderTexture, instance._groundTextureID);
    }
    instance._screenSpaceEntities.clear();
    instance._lightEngine.clear();
}

void GameRender::addQuad(size_t textureID, const sf::VertexArray& quad, RenderLayer layer)
{
    sf::VertexArray* va(&getInstance()->_vertices[layer][textureID]);
    va->append(quad[0]);
    va->append(quad[1]);
    va->append(quad[2]);
    va->append(quad[3]);
}

void GameRender::addShadowCaster(const Vec2& position, float radius)
{
    getInstance()->_screenSpaceEntities.push_back(ShadowCaster(position, radius));
}

size_t GameRender::registerTexture(std::string filename, bool isRepeated)
{
    GameRender& instance = *getInstance();

    instance._textures.push_back(sf::Texture());
    instance._textures.back().setRepeated(isRepeated);
    instance._textures.back().setSmooth(true);
    instance._vertices[RenderLayer::RENDER].push_back(sf::VertexArray(sf::Quads, 0));
    instance._vertices[RenderLayer::GROUND].push_back(sf::VertexArray(sf::Quads, 0));
    instance._vertices[RenderLayer::BLOOM].push_back(sf::VertexArray(sf::Quads, 0));

    if (!instance._textures.back().loadFromFile(filename)) {
        std::cerr << "Error: cannot load texture '" << filename << "'" << std::endl;
    }

    return instance._textures.size() - 1;
}

void GameRender::renderVertexArray(const sf::VertexArray& va, sf::RenderTexture& target)
{
    sf::RenderStates states;
    getInstance()->_translateToFocus(states.transform);
    target.draw(va, states);
}

void GameRender::renderVertexArray(const sf::VertexArray& va, sf::RenderTexture& target, sf::RenderStates states)
{
    getInstance()->_translateToFocus(states.transform);
    target.draw(va, states);
}

void GameRender::renderVertexArray(const sf::VertexArray& va, sf::RenderTexture& target, size_t textureID)
{
    GameRender& instance = *getInstance();

    sf::RenderStates states;
    instance._translateToFocus(states.transform);
    states.texture = &instance._textures[textureID];
    target.draw(va, states);
}

void GameRender::_renderVertices(std::vector<sf::VertexArray>& vertices, sf::RenderTexture& target, sf::RenderStates& states)
{
    GameRender& instance = *getInstance();

    size_t size(vertices.size());
    for (size_t i(0); i < size; ++i)
    {
        if (vertices[i].getVertexCount())
        {
            states.texture = &instance._textures[i];
            target.draw(vertices[i], states);
            ++instance._drawCalls;
        }
    }
}

void GameRender::display(sf::RenderTarget* target)
{
    GameRender& instance = *getInstance();

    sf::Transform tf;
    tf.scale(instance._quality, instance._quality);
    _translateToFocus(tf);
    sf::RenderStates states;
    states.transform = tf;

    renderGround();

    // Subtle dark perimeter line showing map edges
    sf::RectangleShape border(sf::Vector2f(static_cast<float>(MAP_SIZE), static_cast<float>(MAP_SIZE)));
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(145, 42, 42, 130));
    border.setOutlineThickness(5.0f);
    instance._renderTexture.draw(border, states);

    instance._renderVertices(instance._vertices[RenderLayer::RENDER], instance._renderTexture, states);

    if (instance._nightBlend > 0.01f)
    {
        sf::Sprite lightSprite(instance._lightEngine.render());
        instance._renderTexture.draw(lightSprite, sf::BlendMultiply);
    }

    instance._renderTexture.display();

    sf::Sprite renderSprite(instance._renderTexture.getTexture());
    renderSprite.setScale(instance._ratio, instance._ratio);
    target->draw(renderSprite);
}

bool GameRender::isVisible(WorldEntity* entity)
{
    return isVisible(entity->getCoord(), 2 * CELL_SIZE);
}

bool GameRender::isVisible(const Vec2& position, float radius)
{
    GameRender& instance = *getInstance();

    float screenPosX = position.x - instance._focus.x;
    float screenPosY = position.y - instance._focus.y;

    return (std::abs(screenPosX) < instance._baseOffset.x + radius &&
            std::abs(screenPosY) < instance._baseOffset.y + radius);
}

const sf::Texture& GameRender::getBlur(const sf::Texture& texture)
{
    return getInstance()->_blur(texture);
}

void GameRender::initGround(size_t textureID, sf::VertexArray& quad)
{
    GameRender& instance = *getInstance();

    instance._groundTextureID = textureID;
    instance._groundQuad = quad;
    instance._groundTexture.clear(sf::Color(0, 0, 0, 0));
}

void GameRender::renderGround()
{
    GameRender& instance = *getInstance();

    sf::RenderStates states;
    instance._renderVertices(instance._vertices[RenderLayer::GROUND], instance._groundTexture, states);
    instance._groundTexture.display();

    sf::Sprite groundSprite(instance._groundTexture.getTexture());
    groundSprite.setScale(instance._quality, instance._quality);
    float tx = (instance._focus.x + instance._shakeOffset.x - instance._baseOffset.x) * instance._quality;
    float ty = (instance._focus.y + instance._shakeOffset.y - instance._baseOffset.y) * instance._quality;

    groundSprite.setPosition(-tx, -ty);
    instance._renderTexture.draw(groundSprite, states);
}

void GameRender::fadeGround()
{
    GameRender& instance = *getInstance();

    const sf::Vector2i size(instance._groundTexture.getSize());
    sf::RectangleShape rectangle(sf::Vector2f(static_cast<float>(size.x), static_cast<float>(size.y)));
    rectangle.setFillColor(sf::Color(255, 255, 255, 254));
    instance._groundTexture.draw(rectangle, sf::BlendMultiply);
}

void GameRender::_translateToFocus(sf::Transform& transform)
{
    GameRender& instance = *getInstance();
    transform.translate(
        instance._baseOffset.x - (instance._focus.x + instance._shakeOffset.x),
        instance._baseOffset.y - (instance._focus.y + instance._shakeOffset.y)
    );
}

LightEngine& GameRender::getLightEngine()
{
    GameRender& instance = *getInstance();
    return instance._lightEngine;
}

const std::list<ShadowCaster>& GameRender::getScreenSpaceShadowCasters()
{
    return getInstance()->_screenSpaceEntities;
}
