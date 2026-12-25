#ifndef EVENTMANAGER_HPP_INCLUDED
#define EVENTMANAGER_HPP_INCLUDED

#include <SFML/Graphics.hpp>
#include "UnitedEngine/Vec2.h"

class EventManager
{
public:
    EventManager();
    void init(sf::RenderWindow* window);
    sf::Vector2i getMousePosition() const;
    Vec2 getMouseWorldPosition() const;

    bool isKeyPressed(sf::Keyboard::Key key) const;
    bool isLeftMousePressed() const;
    bool hasFocus() const;

    void addScrollDelta(float delta);
    float consumeScrollDelta();

private:
    sf::RenderWindow* _window;
    float _scrollDelta;
};

#endif // EVENTMANAGER_HPP_INCLUDED
