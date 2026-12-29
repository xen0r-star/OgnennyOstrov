#include "models/entities/Entity.h"

#include <algorithm>

void Entity::takeDamage(const float amount) {
    health = std::max(0.f, health - amount);
}
