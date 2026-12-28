#ifndef OGNENNYOSTROV_MENUVIEW_H
#define OGNENNYOSTROV_MENUVIEW_H

#include <SFML/Graphics.hpp>

/** Drawing of the main menu */

class MenuView {
public:
    static constexpr int BUTTON_COUNT = 4;

    static sf::FloatRect buttonArea(int index, sf::Vector2f center);
    void draw(sf::RenderWindow& window, const sf::Font& font, int selection) const;

private:
    static void drawSoonRibbon(sf::RenderWindow& window, const sf::Font& font, sf::FloatRect button);
};

#endif // OGNENNYOSTROV_MENUVIEW_H
