#ifndef OGNENNYOSTROV_OPTIONSVIEW_H
#define OGNENNYOSTROV_OPTIONSVIEW_H

#include "core/Settings.h"
#include <SFML/Graphics.hpp>

/** Drawing of the options, in the main menu or on top of the game */

class OptionsView {
public:
    // Rows of the menu, from top to bottom
    enum Row { BRIGHTNESS, VOLUME, CHARACTER, BACK };
    static constexpr int ROW_COUNT = 4;

    OptionsView();

    // Areas of the left and right buttons of a row
    static sf::FloatRect previousArea(Row row, sf::Vector2f center);
    static sf::FloatRect nextArea(Row row, sf::Vector2f center);
    static sf::FloatRect backArea(sf::Vector2f center);

    void draw(
        sf::RenderWindow& window, const sf::Font& font, const Settings& settings,
        int selection, bool showSelection, bool overGame
    ) const;

private:
    void drawCharacter(sf::RenderWindow& window, int character) const;

    sf::Texture m_spriteSheet;
};

#endif // OGNENNYOSTROV_OPTIONSVIEW_H
