#ifndef OGNENNYOSTROV_PLAYERCONTROLLER_H
#define OGNENNYOSTROV_PLAYERCONTROLLER_H

#include "models/entities/Character.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>

/** Moves and aims the player with the keyboard and the mouse, or with a gamepad */

class PlayerController {
public:
    PlayerController();

    void update(Character& player, const sf::RenderWindow& window, const sf::View& camera);

    // The trigger has to be released once before the next shot
    void disarm();

private:
    static void updateMovement(Character& player);
    void updateAim(Character& player, const sf::RenderWindow& window, const sf::View& camera);
    void updateTrigger(Character& player);

    bool m_triggerArmed;
    bool m_usingGamepad;
    sf::Vector2i m_lastMouse;
};

#endif // OGNENNYOSTROV_PLAYERCONTROLLER_H
