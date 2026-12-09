#include "models/map/MapGenerator.h"
#include <algorithm>

Map MapGenerator::generateMap(const int height, const int width, const unsigned int seed) {
    Map map;
    std::mt19937 rng(seed);

    constexpr int margin = 8;
    constexpr int border = margin + 1;

    initMap(map, height + 2 * border, width + 2 * border);
    buildMapBorder(map, rng, margin);

    const Rect playZone {
        .x = border, .y = border,
        .w = width,  .h = height
    };

    addGuardPaths(map, rng, playZone);
    addRailPaths(map, rng, playZone);
    buildHouseFloors(map, rng, playZone);
    buildStoneZones(map, rng, playZone);

    correctionsGuardPaths(map, rng, playZone);

    buildHouseWalls(map, rng, playZone);
    addHousePaths(map, rng, playZone);
    addHouseDoors(map, rng, playZone);
    addHouseDecorations(map, rng, playZone);

    addDecorations(map, rng, playZone);
    addChests(map, rng, playZone);

    buildCollision(map);

    constexpr int SPAWN_INSET = 3; // Cases entre le bord de la zone et le point d'apparition

    const int left   = playZone.x + SPAWN_INSET;
    const int right  = playZone.x + playZone.w - 1 - SPAWN_INSET;
    const int top    = playZone.y + SPAWN_INSET;
    const int bottom = playZone.y + playZone.h - 1 - SPAWN_INSET;

    map.spawns = { {left, top}, {right, top}, {left, bottom}, {right, bottom} };
    std::shuffle(map.spawns.begin(), map.spawns.end(), rng); // coin différent à chaque partie

    return map;
}
