#ifndef OGNENNYOSTROV_PATHFINDING_H
#define OGNENNYOSTROV_PATHFINDING_H

#include "models/map/Tile.h"
#include <SFML/System/Vector2.hpp>
#include <vector>

/** Shortest path on the map */

// Returns the points to follow up to the target, or an empty list if there is no way
std::vector<sf::Vector2f> findPath(const Map& map, sf::Vector2f from, sf::Vector2f to);

#endif // OGNENNYOSTROV_PATHFINDING_H
