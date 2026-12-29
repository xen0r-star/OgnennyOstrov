#include "controllers/client/MenuController.h"

#include "views/menu/Drawing.h"
#include "views/menu/MenuView.h"

namespace {
    constexpr int BUTTON_COUNT = MenuView::BUTTON_COUNT;

    constexpr MenuAction BUTTON_ACTIONS[BUTTON_COUNT] = {
        MenuAction::Play, MenuAction::Multiplayer, MenuAction::Options, MenuAction::Quit
    };
}

MenuController::MenuController()
    : m_selection(0) {}

MenuAction MenuController::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    const sf::Vector2f center = windowCenter(window);

    if (event.type == sf::Event::MouseMoved) {
        const sf::Vector2f mouse = mouseToView(window, event.mouseMove.x, event.mouseMove.y);
        for (int i = 0; i < BUTTON_COUNT; i++) {
            if (MenuView::buttonArea(i, center).contains(mouse)) m_selection = i;
        }
    }

    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mouse = mouseToView(window, event.mouseButton.x, event.mouseButton.y);
        for (int i = 0; i < BUTTON_COUNT; i++) {
            if (MenuView::buttonArea(i, center).contains(mouse)) return BUTTON_ACTIONS[i];
        }
    }

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Down) m_selection = (m_selection + 1) % BUTTON_COUNT;
        if (event.key.code == sf::Keyboard::Up) m_selection = (m_selection + BUTTON_COUNT - 1) % BUTTON_COUNT;
        if (event.key.code == sf::Keyboard::Enter) return BUTTON_ACTIONS[m_selection];
    }

    return MenuAction::None;
}
