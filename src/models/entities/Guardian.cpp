#include "models/entities/Guardian.h"

#include "models/map/Tiles.h"
#include "utils/Geometry.h"
#include <cmath>
#include <vector>

/** Patrol and vision of the guardians */

namespace {
    constexpr float WALK = 0.55f;
    constexpr float LOOK_SWEEP = 0.5f;   // radians on each side
    constexpr float LOOK_SPEED = 1.6f;
    constexpr float ARRIVAL_DISTANCE = 8.f;

    sf::Vector2f rotate(const sf::Vector2f v, const float angle) {
        return {
            v.x * std::cos(angle) - v.y * std::sin(angle),
            v.x * std::sin(angle) + v.y * std::cos(angle)
        };
    }
}

Guardian::Guardian(const sf::Vector2i startCell, const unsigned int seed)
    : Character(tileCenter(startCell.x, startCell.y)),
      m_rng(seed),
      m_cell(startCell),
      m_previousCell(startCell),
      m_facing(0.f, 1.f),
      m_time(0.f) {}

bool Guardian::isPathCell(const Map& map, const int x, const int y) {
    if (x < 0 || y < 0 || x >= map.width || y >= map.height) return false;

    static const GameMap::Tile PATHS[] = {
        Tiles::PATH_STRAIGHT_1, Tiles::PATH_STRAIGHT_2, Tiles::PATH_STRAIGHT_1_TO_2, Tiles::PATH_CURVE_1,
        Tiles::PATH_CURVE_2, Tiles::PATH_CROSSROADS, Tiles::PATH_T_JUNCTION, Tiles::PATH_END
    };

    for (const GameMap::Tile& tile : map.cells[y][x].layers) {
        for (const GameMap::Tile& path : PATHS) {
            if (sameTexture(tile.texture, path.texture)) return true;
        }
    }
    return false;
}

void Guardian::update(const sf::Time dt, const Map& map) {
    m_time += dt.asSeconds();

    if (length(tileCenter(m_cell.x, m_cell.y) - getPosition()) < ARRIVAL_DISTANCE) chooseNextCell(map);

    const sf::Vector2f toTarget = tileCenter(m_cell.x, m_cell.y) - getPosition();
    const float distance = length(toTarget);
    const sf::Vector2f direction = distance > 0.001f ? toTarget / distance : m_facing;
    setDirection(direction * WALK);

    // His head turns left and right while he walks
    m_facing = rotate(direction, std::sin(m_time * LOOK_SPEED) * LOOK_SWEEP);
    setAimDirection(m_facing);
    Character::update(dt, map);
}

// Random neighbor path, he only turns back in a dead end
void Guardian::chooseNextCell(const Map& map) {
    const sf::Vector2i neighbors[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    std::vector<sf::Vector2i> choices;
    for (const sf::Vector2i& step : neighbors) {
        const sf::Vector2i next = m_cell + step;

        if (next == m_previousCell) continue;
        if (!isPathCell(map, next.x, next.y)) continue;
        if (!Character::canStandAt(tileCenter(next.x, next.y), map)) continue;

        choices.push_back(next);
    }

    if (choices.empty()) choices.push_back(m_previousCell);

    std::uniform_int_distribution<std::size_t> pick(0, choices.size() - 1);
    m_previousCell = m_cell;
    m_cell = choices[pick(m_rng)];
}

bool Guardian::detectPrisoner(const Character& target, const Map& map) const {
    return !target.isHidden(map) && looksAt(target.getPosition(), VIEW_RANGE, map);
}

bool Guardian::looksAt(const sf::Vector2f point, const float range, const Map& map) const {
    const sf::Vector2f toPoint = point - getPosition();
    const float distance = length(toPoint);
    if (distance < 1.f) return true;
    if (distance > range) return false;

    const sf::Vector2f direction = toPoint / distance;
    const float cosAngle = direction.x * m_facing.x + direction.y * m_facing.y;
    if (cosAngle < std::cos(VIEW_ANGLE / 2.f * DEG_TO_RAD)) return false;

    // A shorter ray means that a wall is in between
    return Character::castRay(getPosition(), direction, distance, map) >= distance;
}
