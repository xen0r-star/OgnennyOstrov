#include "models/entities/Guardian.h"

#include "core/Config.h"
#include "models/map/Tiles.h"
#include <cmath>
#include <vector>

namespace {
    constexpr float WALK = 0.55f;        // vitesse (x vitesse d'un prisonnier) : il ne s'arrête jamais
    constexpr float LOOK_SWEEP = 0.5f;   // il tourne la tête de ±0.5 radian (≈ 30°) autour de sa direction
    constexpr float LOOK_SPEED = 1.6f;   // vitesse de ce balayage

    float length(const sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

    sf::Vector2f pathCenter(const sf::Vector2i cell) {
        return {static_cast<float>(cell.x * TILE_STEP) + TILE_SIZE / 2.f,
                static_cast<float>(cell.y * TILE_STEP) + TILE_SIZE / 2.f};
    }

    sf::Vector2f rotate(const sf::Vector2f v, const float angle) {
        return {v.x * std::cos(angle) - v.y * std::sin(angle),
                v.x * std::sin(angle) + v.y * std::cos(angle)};
    }
}

Guardian::Guardian(const sf::Vector2i startCell, const unsigned int seed)
    : Character({0.f, 0.f}), rng(seed), cell(startCell), previousCell(startCell) {
    position = pathCenter(startCell);
}

// Une case de chemin = une case avec une tuile de chemin (les allées grises entre les bâtiments)
bool Guardian::isPathCell(const Map& map, const int x, const int y) {
    if (x < 0 || y < 0 || x >= map.width || y >= map.height) return false;

    static const GameMap::Tile PATHS[] = {
        Tiles::PATH_STRAIGHT_1, Tiles::PATH_STRAIGHT_2, Tiles::PATH_STRAIGHT_1_TO_2, Tiles::PATH_CURVE_1,
        Tiles::PATH_CURVE_2, Tiles::PATH_CROSSROADS, Tiles::PATH_T_JUNCTION, Tiles::PATH_END
    };

    for (const GameMap::Tile& tile : map.cells[y][x].layers) {
        for (const GameMap::Tile& path : PATHS) {
            if (tile.texture.col == path.texture.col && tile.texture.row == path.texture.row) return true;
        }
    }
    return false;
}

void Guardian::update(const sf::Time dt, const Map& map) {
    time += dt.asSeconds();

    // Arrivé au centre de sa case : il choisit la suivante
    const sf::Vector2f toCell = pathCenter(cell) - getPosition();
    if (length(toCell) < 8.f) chooseNextCell(map);

    // Il marche vers sa case...
    const sf::Vector2f toTarget = pathCenter(cell) - getPosition();
    const float distance = length(toTarget);
    const sf::Vector2f direction = distance > 0.001f ? toTarget / distance : facing;
    setDirection(direction * WALK);

    // ...et regarde devant lui en tournant la tête de gauche à droite
    facing = rotate(direction, std::sin(time * LOOK_SPEED) * LOOK_SWEEP);
    setAimDirection(facing);
    Character::update(dt, map);
}

// Il prend un chemin voisin au hasard, sans revenir en arrière (sauf cul-de-sac)
void Guardian::chooseNextCell(const Map& map) {
    const sf::Vector2i neighbours[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    std::vector<sf::Vector2i> choices;
    for (const sf::Vector2i& step : neighbours) {
        const sf::Vector2i next = cell + step;
        if (next == previousCell) continue;
        if (!isPathCell(map, next.x, next.y)) continue;
        if (!Character::canStandAt(pathCenter(next), map)) continue;   // chemin bouché (caisse, mur...)
        choices.push_back(next);
    }

    if (choices.empty()) choices.push_back(previousCell);   // cul-de-sac : demi-tour

    const sf::Vector2i next = choices[std::uniform_int_distribution<std::size_t>(0, choices.size() - 1)(rng)];
    previousCell = cell;
    cell = next;
}

// Le gardien voit un prisonnier s'il regarde vers lui et que le prisonnier n'est pas caché dans un buisson
bool Guardian::detectPrisoner(const Character& target, const Map& map) const {
    return !target.isHidden(map) && looksAt(target.getPosition(), VIEW_RANGE, map);
}

// Ce point est-il dans son cône, à moins de `range`, sans mur entre eux ?
// (les bots s'en servent avec une portée un peu plus grande, pour s'écarter avant d'être vus)
bool Guardian::looksAt(const sf::Vector2f point, const float range, const Map& map) const {
    const sf::Vector2f toPoint = point - getPosition();
    const float distance = length(toPoint);
    if (distance < 1.f) return true;
    if (distance > range) return false;                                       // trop loin

    constexpr float DEG_TO_RAD = 3.14159265f / 180.f;
    const sf::Vector2f direction = toPoint / distance;
    const float cosAngle = direction.x * facing.x + direction.y * facing.y;
    if (cosAngle < std::cos(VIEW_ANGLE / 2.f * DEG_TO_RAD)) return false;     // pas dans son cône

    return Character::castRay(getPosition(), direction, distance, map) >= distance;   // un mur entre eux ?
}
