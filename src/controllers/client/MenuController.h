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
    MenuController();

    MenuAction handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    [[nodiscard]] int getSelection() const { return m_selection; }

private:
    int m_selection;
};

#endif // OGNENNYOSTROV_MENUCONTROLLER_H
