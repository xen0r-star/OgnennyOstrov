#include "controllers/client/PlayerController.h"

#include "utils/Geometry.h"
#include <SFML/System/Clock.hpp>
#include <SFML/Window/Joystick.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <cmath>

namespace {
    constexpr unsigned int GAMEPAD = 0;
    constexpr float DEAD_ZONE = 0.25f;
    constexpr float GAMEPAD_AIM_DISTANCE = 400.f;
    constexpr float AIM_SHARPNESS = 20.f;
    constexpr float TRIGGER_THRESHOLD = 50.f;
    constexpr float TWO_PI = 6.28318530718f;

    constexpr sf::Joystick::Axis AIM_X = sf::Joystick::U;
    constexpr sf::Joystick::Axis AIM_Y = sf::Joystick::V;

    // Windows puts both triggers on the Z axis, Linux gives the right one its own axis
    bool isRightTriggerPressed() {
#ifdef _WIN32
        return sf::Joystick::getAxisPosition(GAMEPAD, sf::Joystick::Z) < -TRIGGER_THRESHOLD;
#else
        return sf::Joystick::getAxisPosition(GAMEPAD, sf::Joystick::R) > TRIGGER_THRESHOLD;
#endif
    }

    bool isKeyPressed(const sf::Keyboard::Key first, const sf::Keyboard::Key second) {
        return sf::Keyboard::isKeyPressed(first) || sf::Keyboard::isKeyPressed(second);
    }

    sf::Vector2f readStick(const sf::Joystick::Axis axisX, const sf::Joystick::Axis axisY) {
        const float x = sf::Joystick::getAxisPosition(GAMEPAD, axisX) / 100.f;
        const float y = sf::Joystick::getAxisPosition(GAMEPAD, axisY) / 100.f;

        if (length({x, y}) < DEAD_ZONE) return {0.f, 0.f};
        return {x, y};
    }
}

PlayerController::PlayerController()
    : m_triggerArmed(false),
      m_usingGamepad(false) {}

void PlayerController::disarm() {
    m_triggerArmed = false;
}

void PlayerController::update(Character& player, const sf::RenderWindow& window, const sf::View& camera) {
    updateMovement(player);
    updateAim(player, window, camera);
    updateTrigger(player);
}

void PlayerController::updateMovement(Character& player) {
    sf::Vector2f direction(0.f, 0.f);

    if (isKeyPressed(sf::Keyboard::Z, sf::Keyboard::Up)) direction.y -= 1.f;
    if (isKeyPressed(sf::Keyboard::S, sf::Keyboard::Down)) direction.y += 1.f;
    if (isKeyPressed(sf::Keyboard::Q, sf::Keyboard::Left)) direction.x -= 1.f;
    if (isKeyPressed(sf::Keyboard::D, sf::Keyboard::Right)) direction.x += 1.f;

    direction += readStick(sf::Joystick::X, sf::Joystick::Y);

    const float speed = length(direction);
    if (speed > 1.f) direction /= speed;

    player.setDirection(direction);
}

void PlayerController::updateAim(Character& player, const sf::RenderWindow& window, const sf::View& camera) {
    static sf::Clock clock;
    static float aimAngle = 0.f;
    const float dt = std::min(clock.restart().asSeconds(), 0.05f);

    const sf::Vector2f aim = readStick(AIM_X, AIM_Y);
    const sf::Vector2i mouse = sf::Mouse::getPosition(window);
    const bool aiming = aim.x != 0.f || aim.y != 0.f;

    if (mouse != m_lastMouse) m_usingGamepad = false;
    if (aiming) m_usingGamepad = true;
    m_lastMouse = mouse;

    if (!m_usingGamepad) {
        const sf::Vector2f toMouse = window.mapPixelToCoords(mouse, camera) - player.getPosition();
        aimAngle = std::atan2(toMouse.y, toMouse.x);
        player.setAimDirection(toMouse);
        return;
    }

    if (aiming) {
        // remainder keeps the shortest way around the circle
        const float target = std::atan2(aim.y, aim.x);
        const float difference = std::remainder(target - aimAngle, TWO_PI);
        aimAngle += difference * (1.f - std::exp(-AIM_SHARPNESS * dt));
    }

    player.setAimDirection({
        std::cos(aimAngle) * GAMEPAD_AIM_DISTANCE,
        std::sin(aimAngle) * GAMEPAD_AIM_DISTANCE
    });
}

void PlayerController::updateTrigger(Character& player) {
    const bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Left) || isRightTriggerPressed();

    if (!pressed) m_triggerArmed = true;
    player.setTrigger(pressed && m_triggerArmed);
}
