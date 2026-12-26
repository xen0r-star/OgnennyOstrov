#include "models/map/PathFinding.h"

#include "core/Config.h"
#include "models/entities/Character.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace {
    sf::Vector2i cellOf(const sf::Vector2f position) {
        return {static_cast<int>(std::floor(position.x / TILE_STEP)),
                static_cast<int>(std::floor(position.y / TILE_STEP))};
    }

    sf::Vector2f cellCenter(const sf::Vector2i cell) {
        return {static_cast<float>(cell.x * TILE_STEP) + TILE_SIZE / 2.f,
                static_cast<float>(cell.y * TILE_STEP) + TILE_SIZE / 2.f};
    }
}

// Parcours en largeur (BFS) : on part de la case de départ et on avance comme une tache d'huile,
// case par case. La première fois qu'on touche l'arrivée, on a le chemin le plus court.
std::vector<sf::Vector2f> findPath(const Map& map, const sf::Vector2f from, const sf::Vector2f to) {
    const sf::Vector2i start = cellOf(from);
    const sf::Vector2i goal = cellOf(to);
    const auto inside = [&map](const sf::Vector2i c) { return c.x >= 0 && c.y >= 0 && c.x < map.width && c.y < map.height; };
    if (!inside(start) || !inside(goal)) return {};

    // cameFrom[case] = la case d'où on est arrivé (-1 = pas encore visitée)
    std::vector<int> cameFrom(map.width * map.height, -1);
    const auto index = [&map](const sf::Vector2i c) { return c.y * map.width + c.x; };
    const auto walkable = [&](const sf::Vector2i c) { return inside(c) && Character::canStandAt(cellCenter(c), map); };

    std::queue<sf::Vector2i> toVisit;
    toVisit.push(start);
    cameFrom[index(start)] = index(start);

    while (!toVisit.empty() && cameFrom[index(goal)] == -1) {
        const sf::Vector2i cell = toVisit.front();
        toVisit.pop();

        // Les 8 cases autour : 4 droites + 4 en diagonale
        for (const sf::Vector2i step : {sf::Vector2i(1, 0), sf::Vector2i(-1, 0), sf::Vector2i(0, 1), sf::Vector2i(0, -1),
                                        sf::Vector2i(1, 1), sf::Vector2i(1, -1), sf::Vector2i(-1, 1), sf::Vector2i(-1, -1)}) {
            const sf::Vector2i next = cell + step;
            if (!inside(next) || cameFrom[index(next)] != -1) continue;   // hors de la carte ou déjà vue
            if (next != goal && !walkable(next)) continue;                  // mur, caisse...

            // En diagonale, les deux cases du coin doivent être libres, sinon il couperait l'angle d'un mur
            const bool diagonal = step.x != 0 && step.y != 0;
            if (diagonal && (!walkable({cell.x + step.x, cell.y}) || !walkable({cell.x, cell.y + step.y}))) continue;

            cameFrom[index(next)] = index(cell);
            toVisit.push(next);
        }
    }

    if (cameFrom[index(goal)] == -1) return {};   // inaccessible

    // On remonte de l'arrivée jusqu'au départ, puis on retourne la liste
    std::vector<sf::Vector2f> path = {to};
    for (int i = cameFrom[index(goal)]; i != index(start); i = cameFrom[i]) {
        path.push_back(cellCenter({i % map.width, i / map.width}));
    }
    std::reverse(path.begin(), path.end());
    return path;
}
