#ifndef OGNENNYOSTROV_MENUCONTROLLER_H
#define OGNENNYOSTROV_MENUCONTROLLER_H

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

/** Input of the main menu */

enum class MenuAction {
    None,
    Play,
    Multiplayer,
    Options,
    Quit
};

class MenuController {
public:
    MenuAction handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    [[nodiscard]] int getSelection() const { return selection; }

private:
    int selection = 0;
};

#endif // OGNENNYOSTROV_MENUCONTROLLER_H
