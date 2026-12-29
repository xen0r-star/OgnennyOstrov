#include "views/menu/EndView.h"

#include "views/menu/Drawing.h"

void EndView::drawVictory(sf::RenderWindow& window, const sf::Font& font, const bool usingGamepad) const {
    const std::string message = "Tu t'es évadé : tu es le dernier prisonnier en vie";
    drawScreen(window, font, "Victoire !", message, WALL_LIGHT, usingGamepad);
}

void EndView::drawDefeat(sf::RenderWindow& window, const sf::Font& font, const bool usingGamepad) const {
    drawScreen(window, font, "Défaite", "Tu n'as pas survécu", HEALTH_LOW, usingGamepad);
}

void EndView::drawScreen(
    sf::RenderWindow& window, const sf::Font& font,
    const std::string& title, const std::string& message,
    const sf::Color titleColor, const bool usingGamepad
) {
    const sf::Vector2f c = windowCenter(window);
    const std::string help = usingGamepad ? "A : rejouer   B : menu" : "Entrée : rejouer   Échap : menu";

    drawDim(window);
    drawText(window, font, title, 90, c.x, c.y - 80.f, titleColor, 5.f);
    drawText(window, font, message, 36, c.x, c.y + 10.f, PARCHMENT, 3.f);
    drawText(window, font, help, 28, c.x, c.y + 80.f, PARCHMENT, 2.f);
}
