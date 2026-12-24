#include "MenuView.h"

#include "Drawing.h"
#include <string>

static const std::string BUTTON_LABELS[4] = {"Jouer", "Multijoueur", "Options", "Quitter"};
static constexpr MenuAction BUTTON_ACTIONS[4] = {
    MenuAction::Play, MenuAction::Multiplayer, MenuAction::Options, MenuAction::Quit
};

// Clickable area of button number i
static sf::FloatRect buttonArea(int i, sf::Vector2f center) {
    return sf::FloatRect(center.x - 170, center.y - 110 + i * 76, 340, 56);
}

MenuAction MenuView::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    const sf::Vector2f center = windowCenter(window);

    if (event.type == sf::Event::MouseMoved) {
        const sf::Vector2f mouse = mouseToView(window, event.mouseMove.x, event.mouseMove.y);
        for (int i = 0; i < 4; i++) {
            if (buttonArea(i, center).contains(mouse)) {
                selection = i;
            }
        }
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mouse = mouseToView(window, event.mouseButton.x, event.mouseButton.y);
        for (int i = 0; i < 4; i++) {
            if (buttonArea(i, center).contains(mouse)) {
                return BUTTON_ACTIONS[i];
            }
        }
    }

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Down)  selection = (selection + 1) % 4;
        if (event.key.code == sf::Keyboard::Up)    selection = (selection + 3) % 4;
        if (event.key.code == sf::Keyboard::Enter) return BUTTON_ACTIONS[selection];
    }

    return MenuAction::None;
}

void MenuView::draw(sf::RenderWindow& window, const sf::Font& font) {
    const sf::Vector2f center = windowCenter(window);

    drawBackground(window);
    drawText(window, font, "OGNONNY OSTROV", 90, center.x, center.y - 210, WALL_LIGHT, 5);

    for (int i = 0; i < 4; i++) {
        drawButton(window, font, buttonArea(i, center), BUTTON_LABELS[i], i == selection);
    }

    const sf::FloatRect multi = buttonArea(1, center);
    const float right = multi.left + multi.width - 3;
    const float top = multi.top + 3;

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

    // Small green pawn in front of the selected button
    sf::CircleShape pawn(10);
    pawn.setFillColor(sf::Color(53, 194, 122));
    pawn.setOutlineThickness(4);
    pawn.setOutlineColor(sf::Color::White);
    pawn.setPosition(center.x - 208, buttonArea(selection, center).top + 18);
    window.draw(pawn);
}