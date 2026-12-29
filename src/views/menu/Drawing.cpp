#include "views/menu/Drawing.h"

#include <algorithm>

bool buttonHovered = false;

void drawRectangle(
    sf::RenderWindow& window,
    const float x, const float y,
    const float width, const float height,
    const sf::Color color
) {
    sf::RectangleShape shape(sf::Vector2f(width, height));
    shape.setPosition(x, y);
    shape.setFillColor(color);
    window.draw(shape);
}

void drawHealthBar(
    sf::RenderWindow& window,
    const float x, const float y,
    const float width, const float height,
    float ratio
) {
    ratio = std::clamp(ratio, 0.f, 1.f);
    const float border = height / 6.f + 1.f;

    drawRectangle(window, x - border, y - border, width + 2 * border, height + 2 * border, INK);
    drawRectangle(window, x, y, width, height, WOOD_DARK);

    const sf::Color color = ratio > 0.5f ? HEALTH_HIGH : (ratio > 0.25f ? HEALTH_MEDIUM : HEALTH_LOW);
    drawRectangle(window, x, y, width * ratio, height, color);
}

void drawText(
    sf::RenderWindow& window,
    const sf::Font& font, const std::string& message,
    const unsigned int size, const float x, const float y,
    const sf::Color color, const float outline
) {
    sf::Text text(sf::String::fromUtf8(message.begin(), message.end()), font, size);
    text.setFillColor(color);
    text.setOutlineColor(INK);
    text.setOutlineThickness(outline);

    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    text.setPosition(x, y);
    window.draw(text);
}

void drawButton(
    sf::RenderWindow& window,
    const sf::Font& font, const sf::FloatRect area,
    const std::string& message, const bool hovered
) {
    if (area.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)))) {
        buttonHovered = true;
    }

    drawRectangle(window, area.left, area.top + 5, area.width, area.height, WOOD_DARK);
    drawRectangle(window, area.left, area.top, area.width, area.height, INK);
    drawRectangle(window, area.left + 3, area.top + 3, area.width - 6, area.height - 6,
                  hovered ? WOOD_LIGHT : WOOD);
    drawText(window, font, message, 30, area.left + area.width / 2, area.top + area.height / 2);
}

void drawGrid(
    sf::RenderWindow& window,
    const float x, const float y,
    const float width, const float height,
    const sf::Color color
) {
    for (float i = 0; i < width; i += 44) {
        drawRectangle(window, x + i, y, 2, height, color);
    }

    for (float j = 0; j < height; j += 44) {
        drawRectangle(window, x, y + j, width, 2, color);
    }
}

sf::Vector2f windowCenter(const sf::RenderWindow& window) {
    return window.getView().getCenter();
}

sf::Vector2f mouseToView(const sf::RenderWindow& window, const int x, const int y) {
    return window.mapPixelToCoords(sf::Vector2i(x, y));
}

void drawPanel(sf::RenderWindow& window) {
    const sf::Vector2f c = windowCenter(window);
    const float x = c.x - 252;
    const float y = c.y - 322;

    drawRectangle(window, x,      y,      504, 644, INK);
    drawRectangle(window, x + 3,  y + 3,  498, 638, WALL);
    drawRectangle(window, x + 19, y + 19, 466, 606, INK);
    drawRectangle(window, x + 22, y + 22, 460, 600, STONE);
    drawGrid(window, x + 22, y + 22, 460, 600, STONE_LINE);
}

void drawDim(sf::RenderWindow& window) {
    const sf::Vector2f size = window.getView().getSize();
    const sf::Vector2f c = windowCenter(window);
    drawRectangle(window, c.x - size.x / 2, c.y - size.y / 2, size.x, size.y, sf::Color(0, 0, 0, 140));
}

void drawBackground(sf::RenderWindow& window) {
    const sf::Vector2f size = window.getView().getSize();

    window.clear(GRASS);
    drawGrid(window, 0, 0, size.x, size.y, GRASS_LINE);
    drawPanel(window);
}

void drawBrightnessVeil(sf::RenderWindow& window, const int brightness) {
    const sf::View gameView = window.getView();
    const sf::Vector2f size(window.getSize());
    window.setView(sf::View(sf::FloatRect(0.f, 0.f, size.x, size.y)));

    sf::RectangleShape veil(size);
    veil.setFillColor(sf::Color(0, 0, 0, 255 * (100 - brightness) / 100));
    window.draw(veil);

    window.setView(gameView);
}

void drawPawn(sf::RenderWindow& window, const float x, const float y) {
    sf::CircleShape pawn(10);
    pawn.setFillColor(sf::Color(53, 194, 122));
    pawn.setOutlineThickness(4);
    pawn.setOutlineColor(sf::Color::White);
    pawn.setPosition(x, y);
    window.draw(pawn);
}
