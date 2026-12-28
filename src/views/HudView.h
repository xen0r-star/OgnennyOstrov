#ifndef OGNENNYOSTROV_HUDVIEW_H
#define OGNENNYOSTROV_HUDVIEW_H

#include "models/entities/Character.h"
#include "models/world/World.h"
#include <SFML/Graphics.hpp>

/** Information drawn on the screen during a game */

class HudView {
public:
    void draw(sf::RenderWindow& window, const sf::Font& font, const World& world) const;

private:
    static void drawCounters(sf::RenderWindow& window, const sf::Font& font, const World& world);
    static void drawRevealInfo(sf::RenderWindow& window, const sf::Font& font, const World& world);
    static void drawPlayerStatus(sf::RenderWindow& window, const sf::Font& font, const Character& player);
    static void drawOffscreenArrow(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f target);
};

#endif // OGNENNYOSTROV_HUDVIEW_H
