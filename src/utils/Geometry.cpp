#include "utils/Geometry.h"

#include "core/Config.h"
#include <cmath>

float length(const sf::Vector2f vector) {
    return std::sqrt(vector.x * vector.x + vector.y * vector.y);
}

sf::Vector2f tileCenter(const int x, const int y) {
    return {
        static_cast<float>(x * TILE_STEP) + TILE_SIZE / 2.f,
        static_cast<float>(y * TILE_STEP) + TILE_SIZE / 2.f
    };
}
