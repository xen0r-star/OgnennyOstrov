#pragma once
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <algorithm>

struct Map;

class Entity {
public:
    explicit Entity(sf::Vector2f position) : position(position) {}
    virtual ~Entity() = default;

    [[nodiscard]] bool isAlive() const { return health > 0.f; }
    void takeDamage(float amount) { health = std::max(0.f, health - amount); }
    [[nodiscard]] float getHealth() const { return health; }
    [[nodiscard]] const sf::Vector2f& getPosition() const { return position; }

    virtual void update(sf::Time dt, const Map& map) = 0;

protected:
    sf::Vector2f position;
    float health = 100.f;
    float speed = 400.f;
};
