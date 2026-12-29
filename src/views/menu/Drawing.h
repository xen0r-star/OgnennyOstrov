#ifndef OGNENNYOSTROV_DRAWING_H
#define OGNENNYOSTROV_DRAWING_H

#include <SFML/Graphics.hpp>
#include <string>

/** Colors and drawing functions shared by the menus and the HUD */

const sf::Color GRASS(200, 213, 203);
const sf::Color GRASS_LINE(180, 195, 184);
const sf::Color STONE(90, 103, 111);
const sf::Color STONE_LINE(75, 87, 94);
const sf::Color WALL(163, 139, 62);
const sf::Color WALL_LIGHT(194, 168, 88);
const sf::Color INK(42, 38, 32);
const sf::Color WOOD(122, 82, 66);
const sf::Color WOOD_LIGHT(148, 102, 84);
const sf::Color WOOD_DARK(61, 42, 34);
const sf::Color PARCHMENT(243, 236, 217);
const sf::Color HEALTH_HIGH(98, 170, 92);
const sf::Color HEALTH_MEDIUM(230, 160, 60);
const sf::Color HEALTH_LOW(210, 70, 60);

// Set by drawButton when the mouse is over a button, Game uses it for the hand cursor
extern bool buttonHovered;

void drawRectangle(sf::RenderWindow& window, float x, float y, float width, float height, sf::Color color);

// Ratio is the health left, from 0 to 1
void drawHealthBar(sf::RenderWindow& window, float x, float y, float width, float height, float ratio);

// The text is centered on x and y
void drawText(
    sf::RenderWindow& window,
    const sf::Font& font, const std::string& message,
    unsigned int size, float x, float y,
    sf::Color color = PARCHMENT, float outline = 0
);

void drawButton(
    sf::RenderWindow& window,
    const sf::Font& font, sf::FloatRect area,
    const std::string& message, bool hovered = false
);

void drawGrid(sf::RenderWindow& window, float x, float y, float width, float height, sf::Color color);
void drawPanel(sf::RenderWindow& window);
void drawDim(sf::RenderWindow& window);
void drawBackground(sf::RenderWindow& window);
void drawBrightnessVeil(sf::RenderWindow& window, int brightness);

// Small green pawn that shows the selected row of a menu
void drawPawn(sf::RenderWindow& window, float x, float y);

sf::Vector2f windowCenter(const sf::RenderWindow& window);
sf::Vector2f mouseToView(const sf::RenderWindow& window, int x, int y);

#endif // OGNENNYOSTROV_DRAWING_H
