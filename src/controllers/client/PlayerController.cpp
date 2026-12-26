#include "PlayerController.h"
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/Joystick.hpp>
#include <algorithm>
#include <cmath>

namespace {
    constexpr unsigned int PAD = 0;
    constexpr float DEAD_ZONE = 0.25f;
    constexpr float PAD_AIM_DISTANCE = 400.f;
    constexpr float AIM_SHARPNESS = 20.f;
    constexpr float TRIGGER_THRESHOLD = 50.f;
    constexpr float TWO_PI = 6.28318530718f;

    constexpr sf::Joystick::Axis AIM_X = sf::Joystick::U;
    constexpr sf::Joystick::Axis AIM_Y = sf::Joystick::V;

    bool isRightTriggerPressed() {
#ifdef _WIN32
        return sf::Joystick::getAxisPosition(PAD, sf::Joystick::Z) < -TRIGGER_THRESHOLD;
#else
        return sf::Joystick::getAxisPosition(PAD, sf::Joystick::R) > TRIGGER_THRESHOLD;
#endif
    }

    sf::Vector2f readStick(const sf::Joystick::Axis axisX, const sf::Joystick::Axis axisY) {
        const float x = sf::Joystick::getAxisPosition(PAD, axisX) / 100.f;
        const float y = sf::Joystick::getAxisPosition(PAD, axisY) / 100.f;

        if (std::sqrt(x * x + y * y) < DEAD_ZONE) return {0.f, 0.f};
        return {x, y};
    }
}

void PlayerController::update(Character& prisoner, const sf::RenderWindow& window, const sf::View& camera) {
    static sf::Clock clock;
    static float aimAngle = 0.f;
    const float dt = std::min(clock.restart().asSeconds(), 0.05f);

    sf::Vector2f direction(0.f, 0.f);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z) || sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) { direction.y -= 1.f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) { direction.y += 1.f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Q) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) { direction.x -= 1.f; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) { direction.x += 1.f; }

    direction += readStick(sf::Joystick::X, sf::Joystick::Y);

    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length > 1.f) {
        direction /= length;
    }

    prisoner.setDirection(direction);


    const sf::Vector2f aim = readStick(AIM_X, AIM_Y);
    const sf::Vector2i mouse = sf::Mouse::getPosition(window);
    const bool aiming = aim.x != 0.f || aim.y != 0.f;

    if (mouse != lastMouse) usingPad = false;
    if (aiming) usingPad = true;
    lastMouse = mouse;

    if (!usingPad) {
        const sf::Vector2f toMouse = window.mapPixelToCoords(mouse, camera) - prisoner.getPosition();
        aimAngle = std::atan2(toMouse.y, toMouse.x);
        prisoner.setAimDirection(toMouse);
    }
    else {
        if (aiming) {
            const float target = std::atan2(aim.y, aim.x);
            const float diff = std::remainder(target - aimAngle, TWO_PI);
            aimAngle += diff * (1.f - std::exp(-AIM_SHARPNESS * dt));
        }
        prisoner.setAimDirection({
            std::cos(aimAngle) * PAD_AIM_DISTANCE,
            std::sin(aimAngle) * PAD_AIM_DISTANCE
        });
    }


    const bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Left) || isRightTriggerPressed();
    if (!pressed) triggerArmed = true;
    prisoner.setTrigger(pressed && triggerArmed);
}