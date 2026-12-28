#include "models/map/MapGenerator.h"

#include "models/items/ChestLoot.h"
#include "models/map/Tiles.h"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <vector>

/** Puts the chests on the grass, the best weapons are close to the center */

namespace {
    constexpr int CHEST_COUNT     = 24;
    constexpr int CHEST_TRIES     = 5000;
    constexpr int CHEST_MIN_DIST  = 8;   // in tiles
    constexpr int CHEST_CLEARANCE = 1;   // free tiles around a chest

    // Percent chance of common, rare and epic
    constexpr float EDGE_PERCENT[Weapons::TIER_COUNT]   = { 75.f, 22.f,  3.f };
    constexpr float CENTER_PERCENT[Weapons::TIER_COUNT] = { 15.f, 40.f, 45.f };
}

void MapGenerator::addChests(Map& map, std::mt19937& rng, const Rect& playZone) {
    auto inZone = [&](const int x, const int y) {
        return x >= playZone.x && y >= playZone.y && x < playZone.x + playZone.w && y < playZone.y + playZone.h;
    };

    auto isGrass = [&](const int x, const int y) {
        for (const GameMap::Tile& t : map.cells[y][x].layers) {
            if (t.zIndex == GameMap::ZIndex::LAYER_0 && sameTexture(t.texture, Tiles::GROUND_GRASS.texture)) return true;
        }
        return false;
    };

    // A tile replaces the one already on its layer, so a chest must never be on a path or a house
    auto isFree = [&](const int x, const int y) {
        if (!inZone(x, y)) return false;
        for (const GameMap::Tile& t : map.cells[y][x].layers) {
            if (t.zIndex == GameMap::ZIndex::LAYER_0) continue;
            if (sameTexture(t.texture, Tiles::PROP_GRASS_TUFT.texture)) continue;
            return false;
        }
        return true;
    };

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
    std::uniform_real_distribution<float> percent(0.f, 100.f);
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

        // 0 on the edge of the zone and 1 in the middle
        const float halfW = playZone.w / 2.f;
        const float halfH = playZone.h / 2.f;
        const float offsetX = std::abs(x + 0.5f - (playZone.x + halfW)) / halfW;
        const float offsetY = std::abs(y + 0.5f - (playZone.y + halfH)) / halfH;
        const float closeness = 1.f - std::min(1.f, std::max(offsetX, offsetY));

        const float roll = percent(rng);
        float limit = 0.f;
        int tier = Weapons::TIER_COUNT - 1;
        for (int t = 0; t < Weapons::TIER_COUNT; ++t) {
            limit += EDGE_PERCENT[t] + (CENTER_PERCENT[t] - EDGE_PERCENT[t]) * closeness;
            if (roll < limit) {
                tier = t;
                break;
            }
        }

        GameMap::Chest chest;
        chest.x = x;
        chest.y = y;
        chest.tier = tier;
        chest.weapon = Weapons::indexOf(Weapons::TIER_WEAPONS[tier][pickWeapon(rng)]);

        addTile(map, x, y, Tiles::OBJECT_CLOSED_CHEST, GameMap::ZIndex::LAYER_1);
        map.chests.push_back(chest);
    }
}
