#ifndef OGNENNYOSTROV_HITBOX_H
#define OGNENNYOSTROV_HITBOX_H

#include <SFML/System/Vector2.hpp>
#include <vector>

/** Shapes used for the collisions of the map */

namespace Hitbox {
    struct Polygon {
        std::vector<sf::Vector2f> points;
    };

    bool circleTouchesPolygon(sf::Vector2f center, float radius, const Polygon& polygon);

    // Distance before the ray enters the polygon, or maxDistance if it never does
    float rayDistance(sf::Vector2f origin, sf::Vector2f direction, float maxDistance, const Polygon& polygon);
}

#endif // OGNENNYOSTROV_HITBOX_H
