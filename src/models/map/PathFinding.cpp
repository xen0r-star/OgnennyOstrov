#include "models/map/PathFinding.h"

#include "core/Config.h"
#include "models/entities/Character.h"
#include "utils/Geometry.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace {
    sf::Vector2i cellOf(const sf::Vector2f position) {
        return {static_cast<int>(std::floor(position.x / TILE_STEP)),
                static_cast<int>(std::floor(position.y / TILE_STEP))};
    }

    const sf::Vector2i STEPS[8] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
    };
}

// Breadth first search, so the first path that reaches the goal is the shortest
std::vector<sf::Vector2f> findPath(const Map& map, const sf::Vector2f from, const sf::Vector2f to) {
    const sf::Vector2i start = cellOf(from);
    const sf::Vector2i goal = cellOf(to);

    const auto inside = [&map](const sf::Vector2i c) {
        return c.x >= 0 && c.y >= 0 && c.x < map.width && c.y < map.height;
    };
    const auto index = [&map](const sf::Vector2i c) {
        return c.y * map.width + c.x;
    };
    const auto walkable = [&](const sf::Vector2i c) {
        return inside(c) && Character::canStandAt(tileCenter(c.x, c.y), map);
    };

    if (!inside(start) || !inside(goal)) return {};

    // Previous cell of each visited cell, -1 when not visited
    std::vector<int> cameFrom(map.width * map.height, -1);

    std::queue<sf::Vector2i> toVisit;
    toVisit.push(start);
    cameFrom[index(start)] = index(start);

    while (!toVisit.empty() && cameFrom[index(goal)] == -1) {
        const sf::Vector2i cell = toVisit.front();
        toVisit.pop();

        for (const sf::Vector2i step : STEPS) {
            const sf::Vector2i next = cell + step;
            if (!inside(next) || cameFrom[index(next)] != -1) continue;
            if (next != goal && !walkable(next)) continue;

            // A diagonal step would cut the corner of a wall if one of the two sides is blocked
            const bool diagonal = step.x != 0 && step.y != 0;
            if (diagonal && (!walkable({cell.x + step.x, cell.y}) || !walkable({cell.x, cell.y + step.y}))) continue;

            cameFrom[index(next)] = index(cell);
            toVisit.push(next);
        }
    }

    if (cameFrom[index(goal)] == -1) return {};

    std::vector<sf::Vector2f> path = {to};
    for (int i = cameFrom[index(goal)]; i != index(start); i = cameFrom[i]) {
        path.push_back(tileCenter(i % map.width, i / map.width));
    }
    std::reverse(path.begin(), path.end());
    return path;
}
