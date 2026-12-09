#include "models/items/Weapon.h"
#include "models/map/MapGenerator.h"
#include "models/map/Tiles.h"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <vector>

namespace {
    constexpr int CHEST_COUNT     = 24;    // Number of chests wanted on the map
    constexpr int CHEST_TRIES     = 5000;  // Number of positioning tests
    constexpr int CHEST_MIN_DIST  = 8;     // Min distance (in squares) between two chests
    constexpr int CHEST_CLEARANCE = 1;     // Required radius of empty cells around a chest

    // Chance (in %) of each tier : common, rare, epic
    constexpr int TIER_PERCENT[Weapons::TIER_COUNT] = { 60, 28, 12 };
}

void MapGenerator::addChests(Map& map, std::mt19937& rng, const Rect& playZone) {
    auto inZone = [&](const int x, const int y) {
        return x >= playZone.x && y >= playZone.y && x < playZone.x + playZone.w && y < playZone.y + playZone.h;
    };

    // The ground must be plain grass...
    auto isGrass = [&](const int x, const int y) {
        for (const GameMap::Tile& t : map.cells[y][x].layers) {
            if (t.zIndex == GameMap::ZIndex::Layer0 &&
                t.texture.col == Tiles::GROUND_GRASS.texture.col &&
                t.texture.row == Tiles::GROUND_GRASS.texture.row) {
                return true;
            }
        }
        return false;
    };

    // ...and nothing on the upper layers : paths, house floors and objects are on Layer1,
    // walls, doors, rails and trees on Layer2. Placing a tile on a used layer REPLACES it
    // (see addTile), so a chest on a non-empty cell would erase a path.
    // Only grass tufts are tolerated : they are decoration, without collision
    auto isFree = [&](const int x, const int y) {
        if (!inZone(x, y)) return false;
        for (const GameMap::Tile& t : map.cells[y][x].layers) {
            if (t.zIndex == GameMap::ZIndex::Layer0) continue;
            if (t.texture.col == Tiles::PROP_GRASS_TUFT.texture.col &&
                t.texture.row == Tiles::PROP_GRASS_TUFT.texture.row) continue;
            return false;
        }
        return true;
    };

    // The cell and its surroundings are free : the chest never touches a path, a wall or a bush,
    // and never blocks a passage
    auto roomForChest = [&](const int x, const int y) {
        for (int dy = -CHEST_CLEARANCE; dy <= CHEST_CLEARANCE; ++dy) {
            for (int dx = -CHEST_CLEARANCE; dx <= CHEST_CLEARANCE; ++dx) {
                if (!isFree(x + dx, y + dy)) return false;
            }
        }
        return true;
    };

    std::uniform_int_distribution randX(playZone.x, playZone.x + playZone.w - 1);
    std::uniform_int_distribution randY(playZone.y, playZone.y + playZone.h - 1);
    std::uniform_int_distribution<int> percent(1, 100);
    std::uniform_int_distribution<int> pickWeapon(0, Weapons::WEAPONS_PER_TIER - 1);

    for (int attempt = 0; attempt < CHEST_TRIES && static_cast<int>(map.chests.size()) < CHEST_COUNT; ++attempt) {
        const int x = randX(rng);
        const int y = randY(rng);
        if (!isGrass(x, y) || !roomForChest(x, y)) continue;

        bool farEnough = true;
        for (const GameMap::Chest& other : map.chests) {
            if (std::max(std::abs(x - other.x), std::abs(y - other.y)) < CHEST_MIN_DIST) {
                farEnough = false;
                break;
            }
        }
        if (!farEnough) continue;

        // Tier, then a weapon of this tier
        const int roll = percent(rng);
        int tier = 0;
        for (int limit = TIER_PERCENT[0]; tier < Weapons::TIER_COUNT - 1 && roll > limit; limit += TIER_PERCENT[tier]) {
            ++tier;
        }

        GameMap::Chest chest;
        chest.x = x;
        chest.y = y;
        chest.tier = tier;
        chest.weapon = Weapons::indexOf(Weapons::TIER_WEAPONS[tier][pickWeapon(rng)]);

        addTile(map, x, y, Tiles::OBJECT_CLOSED_CHEST, GameMap::ZIndex::Layer1);
        map.chests.push_back(chest);
    }
}
