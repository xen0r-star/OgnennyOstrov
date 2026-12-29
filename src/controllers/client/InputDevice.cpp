#include "controllers/client/InputDevice.h"

#include <cmath>

namespace {
    constexpr float AXIS_THRESHOLD = 50.f;
    constexpr float STICK_PRESSED = 60.f;
    constexpr float STICK_RELEASED = 30.f;

    // Xbox layout
    constexpr unsigned int BUTTON_A = 0;
    constexpr unsigned int BUTTON_B = 1;
    constexpr unsigned int BUTTON_X = 2;
    constexpr unsigned int BUTTON_START = 7;
}

InputDevice::InputDevice()
    : m_usingGamepad(false),
      m_keyNavigation(false),
      m_heldX(false),
      m_heldY(false) {}

void InputDevice::handleEvent(sf::Event& event, const bool playing) {
    detectDevice(event);
    convertToKeyboard(event, playing);

    if (event.type == sf::Event::KeyPressed) m_keyNavigation = true;
    if (event.type == sf::Event::MouseMoved || event.type == sf::Event::MouseButtonPressed) m_keyNavigation = false;
}

void InputDevice::detectDevice(const sf::Event& event) {
    if (event.type == sf::Event::JoystickButtonPressed) m_usingGamepad = true;

    // Z and R are the triggers, some gamepads do not rest them at 0
    if (event.type == sf::Event::JoystickMoved && std::abs(event.joystickMove.position) > AXIS_THRESHOLD &&
        event.joystickMove.axis != sf::Joystick::Z && event.joystickMove.axis != sf::Joystick::R) {
        m_usingGamepad = true;
    }

    if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed ||
        event.type == sf::Event::MouseMoved) {
        m_usingGamepad = false;
    }
}

void InputDevice::convertToKeyboard(sf::Event& event, const bool playing) {
    sf::Keyboard::Key key = sf::Keyboard::Unknown;

    if (event.type == sf::Event::JoystickButtonPressed) {
        key = keyForButton(event.joystickButton.button, playing);
    }
    if (event.type == sf::Event::JoystickMoved) {
        key = keyForAxis(event.joystickMove.axis, event.joystickMove.position);
    }
    if (key == sf::Keyboard::Unknown) return;

    event.type = sf::Event::KeyPressed;
    event.key.code = key;
}

sf::Keyboard::Key InputDevice::keyForButton(const unsigned int button, const bool playing) {
    switch (button) {
        case BUTTON_A:     return playing ? sf::Keyboard::E : sf::Keyboard::Enter;
        case BUTTON_B:     return playing ? sf::Keyboard::E : sf::Keyboard::Escape;
        case BUTTON_X:     return playing ? sf::Keyboard::R : sf::Keyboard::Unknown;
        case BUTTON_START: return sf::Keyboard::Escape;
        default:           return sf::Keyboard::Unknown;
    }
}

sf::Keyboard::Key InputDevice::keyForAxis(const sf::Joystick::Axis axis, const float position) {
    if (axis == sf::Joystick::PovY) {
        if (position > AXIS_THRESHOLD) return sf::Keyboard::Up;
        if (position < -AXIS_THRESHOLD) return sf::Keyboard::Down;
    }

    if (axis == sf::Joystick::PovX) {
        if (position > AXIS_THRESHOLD) return sf::Keyboard::Right;
        if (position < -AXIS_THRESHOLD) return sf::Keyboard::Left;
    }

    if (axis != sf::Joystick::X && axis != sf::Joystick::Y) return sf::Keyboard::Unknown;

    // The stick has to come back to the middle before it can press again
    bool& held = axis == sf::Joystick::X ? m_heldX : m_heldY;

    if (std::abs(position) < STICK_RELEASED) {
        held = false;
        return sf::Keyboard::Unknown;
    }
    if (std::abs(position) <= STICK_PRESSED || held) return sf::Keyboard::Unknown;

    held = true;
    if (axis == sf::Joystick::X) return position > 0.f ? sf::Keyboard::Right : sf::Keyboard::Left;
    return position > 0.f ? sf::Keyboard::Down : sf::Keyboard::Up;
}
