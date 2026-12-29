#ifndef OGNENNYOSTROV_PAUSEVIEW_H
#define OGNENNYOSTROV_PAUSEVIEW_H

#include <SFML/Graphics.hpp>

/** Drawing of the pause menu, on top of the game */

class PauseView {
public:
    static constexpr int BUTTON_COUNT = 3;

    static sf::FloatRect buttonArea(int index, sf::Vector2f center);
    void draw(sf::RenderWindow& window, const sf::Font& font, int selection) const;
};

#endif // OGNENNYOSTROV_PAUSEVIEW_H
