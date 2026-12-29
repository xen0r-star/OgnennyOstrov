#ifndef OGNENNYOSTROV_ENTITY_H
#define OGNENNYOSTROV_ENTITY_H

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

/** Base of everything that lives and moves on the map */

struct Map;

class Entity {
public:
    virtual ~Entity() = default;

    virtual void update(sf::Time dt, const Map& map) = 0;
    void takeDamage(float amount);

    [[nodiscard]] bool isAlive() const { return health > 0.f; }
    [[nodiscard]] float getHealth() const { return health; }
    [[nodiscard]] const sf::Vector2f& getPosition() const { return position; }

protected:
    sf::Vector2f position{0.f, 0.f};
    float health = 100.f;
    float speed = 400.f;
};

#endif // OGNENNYOSTROV_ENTITY_H
