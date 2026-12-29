#include "controllers/client/OptionsController.h"

#include "views/menu/Drawing.h"
#include "views/menu/OptionsView.h"

namespace {
    constexpr int PERCENT_STEP = 10;
}

OptionsController::OptionsController()
    : m_selection(0),
      m_backRequested(false) {}

bool OptionsController::takeBackRequest() {
    const bool requested = m_backRequested;
    m_backRequested = false;
    return requested;
}

void OptionsController::handleEvent(const sf::Event& event, const sf::RenderWindow& window, Settings& settings) {
    if (event.type == sf::Event::KeyPressed) handleKey(event.key.code, settings);

    if (event.type == sf::Event::MouseButtonPressed) {
        const sf::Vector2f mouse = mouseToView(window, event.mouseButton.x, event.mouseButton.y);
        handleClick(mouse, windowCenter(window), settings);
    }
}

void OptionsController::handleKey(const sf::Keyboard::Key key, Settings& settings) {
    constexpr int ROW_COUNT = OptionsView::ROW_COUNT;

    if (key == sf::Keyboard::Escape) m_backRequested = true;
    if (key == sf::Keyboard::Enter && m_selection == OptionsView::BACK) m_backRequested = true;

    if (key == sf::Keyboard::Down) m_selection = (m_selection + 1) % ROW_COUNT;
    if (key == sf::Keyboard::Up) m_selection = (m_selection + ROW_COUNT - 1) % ROW_COUNT;

    if (key == sf::Keyboard::Left) changeRow(m_selection, -1, settings);
    if (key == sf::Keyboard::Right) changeRow(m_selection, 1, settings);
}

void OptionsController::handleClick(const sf::Vector2f mouse, const sf::Vector2f center, Settings& settings) {
    for (const auto row : {OptionsView::BRIGHTNESS, OptionsView::VOLUME, OptionsView::CHARACTER}) {
        if (OptionsView::previousArea(row, center).contains(mouse)) changeRow(row, -1, settings);
        if (OptionsView::nextArea(row, center).contains(mouse)) changeRow(row, 1, settings);
    }

    if (OptionsView::backArea(center).contains(mouse)) m_backRequested = true;
}

void OptionsController::changeRow(const int row, const int step, Settings& settings) {
    if (row == OptionsView::BRIGHTNESS) settings.changeBrightness(step * PERCENT_STEP);
    if (row == OptionsView::VOLUME) settings.changeVolume(step * PERCENT_STEP);
    if (row == OptionsView::CHARACTER) settings.changeCharacter(step);
}
