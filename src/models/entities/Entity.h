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

    [[nodiscard]] bool isAlive() const { return m_health > 0.f; }
    [[nodiscard]] float getHealth() const { return m_health; }
    [[nodiscard]] const sf::Vector2f& getPosition() const { return m_position; }

protected:
    explicit Entity(sf::Vector2f position);

    sf::Vector2f m_position;
    float m_health;
    float m_speed;
};

#endif // OGNENNYOSTROV_ENTITY_H
