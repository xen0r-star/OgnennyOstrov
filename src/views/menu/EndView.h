#ifndef OGNENNYOSTROV_ENDVIEW_H
#define OGNENNYOSTROV_ENDVIEW_H

#include <SFML/Graphics.hpp>
#include <string>

/** Victory and defeat screens, on top of the game */

class EndView {
public:
    void drawVictory(sf::RenderWindow& window, const sf::Font& font, bool usingGamepad) const;
    void drawDefeat(sf::RenderWindow& window, const sf::Font& font, bool usingGamepad) const;

private:
    static void drawScreen(
        sf::RenderWindow& window, const sf::Font& font,
        const std::string& title, const std::string& message,
        sf::Color titleColor, bool usingGamepad
    );
};

#endif // OGNENNYOSTROV_ENDVIEW_H
