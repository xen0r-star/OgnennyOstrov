#include "PlayerController.h"
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <cmath>
#include <SFML/Window/Joystick.hpp>

namespace {
    constexpr unsigned int PAD = 0;
    constexpr unsigned int BUTTON_FIRE = 5;    // RB
    constexpr float DEAD_ZONE = 0.25f;
    constexpr float PAD_AIM_DISTANCE = 400.f;


    sf::Vector2f readStick(const sf::Joystick::Axis axisX, const sf::Joystick::Axis axisY) {
        const float x = sf::Joystick::getAxisPosition(PAD, axisX) / 100.f;
        const float y = sf::Joystick::getAxisPosition(PAD, axisY) / 100.f;

        if (std::sqrt(x * x + y * y) < DEAD_ZONE) return {0.f, 0.f};
        return {x, y};
    }
}

void PlayerController::update(Prisoner& prisoner, const sf::RenderWindow& window, const sf::View& camera) {
    sf::Vector2f direction(0.f ,0.f);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z)||sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) { direction.y -= 1.f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)||sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) { direction.y += 1.f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Q)||sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) { direction.x -= 1.f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) ||sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) { direction.x += 1.f; }

    direction += readStick(sf::Joystick::X, sf::Joystick::Y);

    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length > 1.f) {
        direction /= length;
    }

    prisoner.setDirection(direction);


    const sf::Vector2f aim = readStick(sf::Joystick::U, sf::Joystick::V);
    const sf::Vector2i mouse = sf::Mouse::getPosition(window);

    if (mouse != lastMouse) usingPad = false;
    if (aim.x != 0.f || aim.y != 0.f) usingPad = true;
    lastMouse = mouse;

    if (!usingPad) {

        const sf::Vector2f mouseWorld = window.mapPixelToCoords(mouse, camera);
        prisoner.setAimDirection(mouseWorld - prisoner.getPosition());
    }
    else if (aim.x != 0.f || aim.y != 0.f) {

        prisoner.setAimDirection(aim * PAD_AIM_DISTANCE);
    }


    const bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Left) || sf::Joystick::isButtonPressed(PAD, BUTTON_FIRE);
    if (!pressed) triggerArmed = true;
    prisoner.setTrigger(pressed && triggerArmed);
}