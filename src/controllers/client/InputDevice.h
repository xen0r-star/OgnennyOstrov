#ifndef OGNENNYOSTROV_INPUTDEVICE_H
#define OGNENNYOSTROV_INPUTDEVICE_H

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Joystick.hpp>

/** Knows which device the user holds and turns the gamepad events into keyboard events */

class InputDevice {
public:
    void handleEvent(sf::Event& event, bool playing);

    [[nodiscard]] bool isGamepad() const { return usingGamepad; }

    // True when the menus are used with the keys or the gamepad instead of the mouse
    [[nodiscard]] bool isKeyNavigation() const { return keyNavigation; }

private:
    void detectDevice(const sf::Event& event);
    void convertToKeyboard(sf::Event& event, bool playing);
    [[nodiscard]] static sf::Keyboard::Key keyForButton(unsigned int button, bool playing);
    sf::Keyboard::Key keyForAxis(sf::Joystick::Axis axis, float position);

    bool usingGamepad = false;
    bool keyNavigation = false;
    bool heldX = false;
    bool heldY = false;
};

#endif // OGNENNYOSTROV_INPUTDEVICE_H
