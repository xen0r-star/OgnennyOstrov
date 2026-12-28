#include "views/menu/PauseView.h"

#include "views/menu/Drawing.h"
#include <string>

namespace {
    const std::string BUTTON_LABELS[PauseView::BUTTON_COUNT] = {"Reprendre", "Options", "Quitter la partie"};
}

sf::FloatRect PauseView::buttonArea(const int index, const sf::Vector2f center) {
    return sf::FloatRect(center.x - 170, center.y - 70 + index * 76, 340, 56);
}

void PauseView::draw(sf::RenderWindow& window, const sf::Font& font, const int selection) const {
    const sf::Vector2f center = windowCenter(window);

    drawDim(window);

    const float x = center.x - 240;
    const float y = center.y - 190;
    drawRectangle(window, x,      y,      480, 380, INK);
    drawRectangle(window, x + 3,  y + 3,  474, 374, WALL);
    drawRectangle(window, x + 10, y + 10, 460, 360, INK);
    drawRectangle(window, x + 13, y + 13, 454, 354, STONE);
    drawGrid(window, x + 13, y + 13, 454, 354, STONE_LINE);

    drawText(window, font, "Pause", 56, center.x, center.y - 125, WALL_LIGHT, 4);

    for (int i = 0; i < BUTTON_COUNT; i++) {
        drawButton(window, font, buttonArea(i, center), BUTTON_LABELS[i], i == selection);
    }

    drawPawn(window, center.x - 208, buttonArea(selection, center).top + 18);
}
