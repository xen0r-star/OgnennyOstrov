#ifndef OGNENNYOSTROV_PAUSECONTROLLER_H
#define OGNENNYOSTROV_PAUSECONTROLLER_H

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

/** Input of the pause menu */

enum class PauseAction {
    None,
    Resume,
    Options,
    Quit
};

class PauseController {
public:
    PauseController();

    PauseAction handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    void reset();

    [[nodiscard]] int getSelection() const { return m_selection; }

private:
    int m_selection;
};

#endif // OGNENNYOSTROV_PAUSECONTROLLER_H
