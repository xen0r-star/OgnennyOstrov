#include "models/entities/Entity.h"

#include <algorithm>

Entity::Entity(const sf::Vector2f position)
    : m_position(position),
      m_health(100.f),
      m_speed(400.f) {}

void Entity::takeDamage(const float amount) {
    m_health = std::max(0.f, m_health - amount);
}
