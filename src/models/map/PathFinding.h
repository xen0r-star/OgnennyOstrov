#ifndef OGNENNYOSTROV_PATHFINDING_H
#define OGNENNYOSTROV_PATHFINDING_H

#include <SFML/System/Vector2.hpp>
#include <vector>

#include "models/map/Tile.h"

// Le chemin le plus court de `from` à `to` en passant de case en case, sans traverser de mur.
// Renvoie les points à suivre dans l'ordre (le dernier est `to`), ou une liste vide si `to` est inaccessible.
std::vector<sf::Vector2f> findPath(const Map& map, sf::Vector2f from, sf::Vector2f to);

#endif // OGNENNYOSTROV_PATHFINDING_H
