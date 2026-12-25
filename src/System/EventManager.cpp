#include "System/EventManager.hpp"
#include "System/GameRender.hpp"

EventManager::EventManager() :
    _window(nullptr),
    _scrollDelta(0.0f)
{
}

void EventManager::init(sf::RenderWindow* window)
{
    _window = window;
    _scrollDelta = 0.0f;
}

bool EventManager::hasFocus() const
{
    return _window != nullptr && _window->hasFocus();
}

bool EventManager::isKeyPressed(sf::Keyboard::Key key) const
{
    if (!hasFocus())
        return false;
    return sf::Keyboard::isKeyPressed(key);
}

sf::Vector2i EventManager::getMousePosition() const
{
    if (!_window)
        return sf::Vector2i(0, 0);

    sf::Vector2i mousePos = sf::Mouse::getPosition(*_window);
    mousePos.x -= static_cast<int>(_window->getSize().x / 2);
    mousePos.y -= static_cast<int>(_window->getSize().y / 2);

    return mousePos;
}

Vec2 EventManager::getMouseWorldPosition() const
{
    if (!_window)
        return Vec2(0.0f, 0.0f);

    return GameRender::screenToWorld(sf::Mouse::getPosition(*_window), *_window);
}

bool EventManager::isLeftMousePressed() const
{
    if (!hasFocus())
        return false;
    return sf::Mouse::isButtonPressed(sf::Mouse::Left);
}

void EventManager::addScrollDelta(float delta)
{
    _scrollDelta += delta;
}

float EventManager::consumeScrollDelta()
{
    float d = _scrollDelta;
    _scrollDelta = 0.0f;
    return d;
}
