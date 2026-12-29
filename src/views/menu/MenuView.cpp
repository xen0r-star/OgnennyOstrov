#include "views/menu/MenuView.h"

#include "views/menu/Drawing.h"
#include <string>

namespace {
    const std::string BUTTON_LABELS[MenuView::BUTTON_COUNT] = {"Jouer", "Multijoueur", "Options", "Quitter"};
    constexpr int MULTIPLAYER_BUTTON = 1;
}

sf::FloatRect MenuView::buttonArea(const int index, const sf::Vector2f center) {
    return sf::FloatRect(center.x - 170, center.y - 110 + index * 76, 340, 56);
}

void MenuView::draw(sf::RenderWindow& window, const sf::Font& font, const int selection) const {
    const sf::Vector2f center = windowCenter(window);

    drawBackground(window);
    drawText(window, font, "OGNONNY OSTROV", 90, center.x, center.y - 210, WALL_LIGHT, 5);

    for (int i = 0; i < BUTTON_COUNT; i++) {
        drawButton(window, font, buttonArea(i, center), BUTTON_LABELS[i], i == selection);
    }

    drawSoonRibbon(window, font, buttonArea(MULTIPLAYER_BUTTON, center));
    drawPawn(window, center.x - 208, buttonArea(selection, center).top + 18);
}

void MenuView::drawSoonRibbon(sf::RenderWindow& window, const sf::Font& font, const sf::FloatRect button) {
    const float right = button.left + button.width - 3;
    const float top = button.top + 3;

    sf::ConvexShape ribbon(4);
    ribbon.setPoint(0, {right - 50, top});
    ribbon.setPoint(1, {right - 22, top});
    ribbon.setPoint(2, {right, top + 22});
    ribbon.setPoint(3, {right, top + 50});
    ribbon.setFillColor(WALL_LIGHT);
    window.draw(ribbon);

    sf::Text soon("SOON", font, 13);
    soon.setFillColor(INK);

    const sf::FloatRect bounds = soon.getLocalBounds();
    soon.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    soon.setPosition(right - 18, top + 18);
    soon.setRotation(45);
    window.draw(soon);
}
