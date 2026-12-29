#include "views/menu/OptionsView.h"

#include "views/menu/Drawing.h"
#include <iostream>
#include <string>

namespace {
    constexpr int CHARACTER_SIZE = 270;   // one skin in player.png
    constexpr float PREVIEW_SIZE = 72.f;
    constexpr float BUTTON_SIZE = 56.f;

    // Top of each row, from the center of the window
    constexpr float ROW_TOP[OptionsView::ROW_COUNT] = {-165.f, -55.f, 70.f, 210.f};
}

OptionsView::OptionsView() {
    if (!m_spriteSheet.loadFromFile("assets/textures/player.png")) {
        std::cerr << "Cannot load assets/textures/player.png" << std::endl;
    }

    m_spriteSheet.setSmooth(true);
}

sf::FloatRect OptionsView::previousArea(const Row row, const sf::Vector2f center) {
    return {center.x - 160, center.y + ROW_TOP[row], BUTTON_SIZE, BUTTON_SIZE};
}

sf::FloatRect OptionsView::nextArea(const Row row, const sf::Vector2f center) {
    return {center.x + 104, center.y + ROW_TOP[row], BUTTON_SIZE, BUTTON_SIZE};
}

sf::FloatRect OptionsView::backArea(const sf::Vector2f center) {
    return {center.x - 100, center.y + ROW_TOP[BACK], 200, BUTTON_SIZE};
}

void OptionsView::draw(
    sf::RenderWindow& window, const sf::Font& font, const Settings& settings,
    const int selection, const bool showSelection, const bool overGame
) const {
    const sf::Vector2f c = windowCenter(window);

    if (overGame) {
        drawDim(window);
        drawPanel(window);
    } else {
        drawBackground(window);
    }

    drawText(window, font, "Options", 46, c.x, c.y - 255, WALL_LIGHT, 3);

    drawText(window, font, "Luminosité", 24, c.x, c.y - 185);
    drawButton(window, font, previousArea(BRIGHTNESS, c), "-");
    drawButton(window, font, nextArea(BRIGHTNESS, c), "+");
    drawText(window, font, std::to_string(settings.getBrightness()) + " %", 30, c.x, c.y - 137);

    drawText(window, font, "Son", 24, c.x, c.y - 75);
    drawButton(window, font, previousArea(VOLUME, c), "-");
    drawButton(window, font, nextArea(VOLUME, c), "+");
    drawText(window, font, std::to_string(settings.getVolume()) + " %", 30, c.x, c.y - 27);

    drawText(window, font, "Personnage", 24, c.x, c.y + 35);
    drawButton(window, font, previousArea(CHARACTER, c), "<");
    drawButton(window, font, nextArea(CHARACTER, c), ">");
    drawCharacter(window, settings.getCharacter());

    drawButton(window, font, backArea(c), "Retour", showSelection && selection == BACK);

    if (showSelection) drawPawn(window, c.x - 208, c.y + ROW_TOP[selection] + 18);
}

void OptionsView::drawCharacter(sf::RenderWindow& window, const int character) const {
    if (m_spriteSheet.getSize().x == 0) return;

    const sf::Vector2f c = windowCenter(window);
    const sf::IntRect frame(character * CHARACTER_SIZE, 0, CHARACTER_SIZE, CHARACTER_SIZE);

    sf::Sprite sprite(m_spriteSheet, frame);
    sprite.setOrigin(CHARACTER_SIZE / 2.f, CHARACTER_SIZE / 2.f);
    sprite.setScale(PREVIEW_SIZE / CHARACTER_SIZE, PREVIEW_SIZE / CHARACTER_SIZE);
    sprite.setPosition(c.x, c.y + 98);
    window.draw(sprite);
}
