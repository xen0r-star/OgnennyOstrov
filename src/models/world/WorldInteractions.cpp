#include "models/world/World.h"

#include "models/map/MapGenerator.h"
#include "models/map/Tiles.h"
#include "utils/Geometry.h"
#include <algorithm>
#include <cmath>

/** Doors and chests that the prisoners can use */

namespace {
    constexpr float DOOR_REACH = TILE_STEP * 1.2f;
    constexpr float CHEST_REACH = TILE_STEP * 1.2f;

    constexpr float UNSTICK_STEP = 2.f;
    constexpr float UNSTICK_MAX_DISTANCE = 40.f;

    float squaredDistance(const sf::Vector2f a, const sf::Vector2f b) {
        const float dx = a.x - b.x;
        const float dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    // Pushes the character out of a door that just closed on him
    bool unstick(Character& character, const Map& map) {
        if (Character::canStandAt(character.getPosition(), map)) return true;

        for (float distance = UNSTICK_STEP; distance <= UNSTICK_MAX_DISTANCE; distance += UNSTICK_STEP) {
            const sf::Vector2f offsets[] = {{distance, 0.f}, {-distance, 0.f}, {0.f, distance}, {0.f, -distance}};

            for (const sf::Vector2f offset : offsets) {
                if (!Character::canStandAt(character.getPosition() + offset, map)) continue;

                character.pushBy(offset, map);
                return true;
            }
        }
        return false;
    }
}

void World::interact() {
    if (!openChestNear(m_player)) toggleNearestDoor();
}

void World::toggleNearestDoor() {
    const sf::Vector2f position = m_player.getPosition();
    const int cellX = static_cast<int>(std::floor(position.x / TILE_STEP));
    const int cellY = static_cast<int>(std::floor(position.y / TILE_STEP));

    GameMap::Tile* door = nullptr;
    int doorX = 0;
    int doorY = 0;
    float bestDistance = DOOR_REACH * DOOR_REACH;

    for (int y = std::max(cellY - 1, 0); y <= std::min(cellY + 1, m_map.height - 1); ++y) {
        for (int x = std::max(cellX - 1, 0); x <= std::min(cellX + 1, m_map.width - 1); ++x) {
            const float distance = squaredDistance(tileCenter(x, y), position);
            if (distance >= bestDistance) continue;

            for (GameMap::Tile& tile : m_map.cells[y][x].layers) {
                const bool isDoor = sameTexture(tile.texture, Tiles::WALL_DOORWAY_CLOSE.texture) ||
                                    sameTexture(tile.texture, Tiles::WALL_DOORWAY_OPEN.texture);
                if (!isDoor) continue;

                bestDistance = distance;
                door = &tile;
                doorX = x;
                doorY = y;
                break;
            }
        }
    }

    if (door == nullptr) return;

    const GameMap::Texture previous = door->texture;
    const bool isOpen = sameTexture(previous, Tiles::WALL_DOORWAY_OPEN.texture);
    door->texture = isOpen ? Tiles::WALL_DOORWAY_CLOSE.texture : Tiles::WALL_DOORWAY_OPEN.texture;
    MapGenerator::buildCellCollision(m_map, doorX, doorY);

    // Somebody is in the way, so the door goes back to its previous state
    if (!hasRoomForEverybody()) {
        door->texture = previous;
        MapGenerator::buildCellCollision(m_map, doorX, doorY);
    }
}

bool World::hasRoomForEverybody() {
    for (const Opponent& opponent : m_opponents) {
        if (!Character::canStandAt(opponent.bot.getPosition(), m_map)) return false;
    }

    for (const Guardian& guardian : m_guardians) {
        if (!Character::canStandAt(guardian.getPosition(), m_map)) return false;
    }

    return unstick(m_player, m_map);
}

bool World::openChestNear(Character& character) {
    GameMap::Chest* nearest = nullptr;
    float bestDistance = CHEST_REACH * CHEST_REACH;

    for (GameMap::Chest& chest : m_map.chests) {
        if (chest.opened) continue;

        const float distance = squaredDistance(tileCenter(chest.x, chest.y), character.getPosition());
        if (distance < bestDistance) {
            bestDistance = distance;
            nearest = &chest;
        }
    }

    if (nearest == nullptr) return false;

    for (GameMap::Tile& tile : m_map.cells[nearest->y][nearest->x].layers) {
        if (sameTexture(tile.texture, Tiles::OBJECT_CLOSED_CHEST.texture)) {
            tile.texture = Tiles::OBJECT_OPEN_CHEST.texture;
        }
    }

    nearest->opened = true;
    character.setWeapon(nearest->weapon);
    MapGenerator::buildCellCollision(m_map, nearest->x, nearest->y);

    return true;
}
