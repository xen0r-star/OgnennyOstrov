#include "models/map/MapGenerator.h"

#include <algorithm>

/** Order of the generation steps, each step needs the tiles of the previous ones */

namespace {
    constexpr int SPAWN_INSET = 3;
}

Map MapGenerator::generateMap(const int height, const int width, const unsigned int seed) {
    Map map;
    std::mt19937 rng(seed);

    constexpr int MARGIN = 8;
    constexpr int BORDER = MARGIN + 1;

    initMap(map, height + 2 * BORDER, width + 2 * BORDER);
    buildMapBorder(map, rng, MARGIN);

    const Rect playZone {
        .x = BORDER, .y = BORDER,
        .w = width,  .h = height
    };

    addGuardPaths(map, rng, playZone);
    addRailPaths(map, rng, playZone);
    buildHouseFloors(map, rng, playZone);
    buildStoneZones(map, rng, playZone);

    repairGuardPaths(map, rng, playZone);

    buildHouseWalls(map, rng, playZone);
    addHousePaths(map, rng, playZone);
    addHouseDoors(map, rng, playZone);
    addHouseDecorations(map, rng, playZone);

    addDecorations(map, rng, playZone);
    addChests(map, rng, playZone);

    buildCollision(map);

    const int left   = playZone.x + SPAWN_INSET;
    const int right  = playZone.x + playZone.w - 1 - SPAWN_INSET;
    const int top    = playZone.y + SPAWN_INSET;
    const int bottom = playZone.y + playZone.h - 1 - SPAWN_INSET;

    map.spawns = { {left, top}, {right, top}, {left, bottom}, {right, bottom} };
    std::shuffle(map.spawns.begin(), map.spawns.end(), rng);

    return map;
}
