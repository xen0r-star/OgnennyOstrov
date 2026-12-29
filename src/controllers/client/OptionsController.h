#ifndef OGNENNYOSTROV_OPTIONSCONTROLLER_H
#define OGNENNYOSTROV_OPTIONSCONTROLLER_H

#include "core/Settings.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

/** Input of the options menu, changes the settings */

class OptionsController {
public:
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window, Settings& settings);

    // Returns true only once each time the user wants to leave the options
    bool takeBackRequest();

    [[nodiscard]] int getSelection() const { return selection; }

private:
    void handleKey(sf::Keyboard::Key key, Settings& settings);
    void handleClick(sf::Vector2f mouse, sf::Vector2f center, Settings& settings);
    static void changeRow(int row, int step, Settings& settings);

    int selection = 0;
    bool backRequested = false;
};

#endif // OGNENNYOSTROV_OPTIONSCONTROLLER_H
