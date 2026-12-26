#pragma once
#include "controllers/client/PlayerController.h"
#include "models/entities/Character.h"

class Player : public Character {
public:
    using Character::Character;
    void handleInput(PlayerController& controller, const sf::RenderWindow& window, const sf::View& camera) {
        controller.update(*this, window, camera);
    }
};
