#include "controllers/client/OptionsController.h"

#include "views/menu/Drawing.h"
#include "views/menu/OptionsView.h"

namespace {
    constexpr int PERCENT_STEP = 10;
}

bool OptionsController::takeBackRequest() {
    const bool requested = backRequested;
    backRequested = false;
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

    if (key == sf::Keyboard::Escape) backRequested = true;
    if (key == sf::Keyboard::Enter && selection == OptionsView::BACK) backRequested = true;

    if (key == sf::Keyboard::Down) selection = (selection + 1) % ROW_COUNT;
    if (key == sf::Keyboard::Up) selection = (selection + ROW_COUNT - 1) % ROW_COUNT;

    if (key == sf::Keyboard::Left) changeRow(selection, -1, settings);
    if (key == sf::Keyboard::Right) changeRow(selection, 1, settings);
}

void OptionsController::handleClick(const sf::Vector2f mouse, const sf::Vector2f center, Settings& settings) {
    for (const auto row : {OptionsView::BRIGHTNESS, OptionsView::VOLUME, OptionsView::CHARACTER}) {
        if (OptionsView::previousArea(row, center).contains(mouse)) changeRow(row, -1, settings);
        if (OptionsView::nextArea(row, center).contains(mouse)) changeRow(row, 1, settings);
    }

    if (OptionsView::backArea(center).contains(mouse)) backRequested = true;
}

void OptionsController::changeRow(const int row, const int step, Settings& settings) {
    if (row == OptionsView::BRIGHTNESS) settings.changeBrightness(step * PERCENT_STEP);
    if (row == OptionsView::VOLUME) settings.changeVolume(step * PERCENT_STEP);
    if (row == OptionsView::CHARACTER) settings.changeCharacter(step);
}
