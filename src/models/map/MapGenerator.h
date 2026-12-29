#ifndef OGNENNYOSTROV_MAPGENERATOR_H
#define OGNENNYOSTROV_MAPGENERATOR_H

#include "models/map/Tile.h"
#include <random>

/** Builds a random map, the same seed always gives the same map */

// Area in tiles
struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

class MapGenerator {
public:
    static Map generateMap(int height, int width, unsigned int seed);
    static void buildCellCollision(Map& map, int x, int y);

private:
    static void initMap(Map& map, int height, int width);
    static void addTile(Map& map, int x, int y, GameMap::Tile tile, int zIndex);
    static bool isTileEmpty(const Map& map, int x, int y, int zIndex);

    static void buildMapBorder(Map& map, std::mt19937& rng, int margin);
    static void addGuardPaths(Map& map, std::mt19937& rng, const Rect& playZone);
    static void addRailPaths(Map& map, std::mt19937& rng, const Rect& playZone);
    static void buildHouseFloors(Map& map, std::mt19937& rng, const Rect& playZone);
    static void buildStoneZones(Map& map, std::mt19937& rng, const Rect& playZone);
    static void repairGuardPaths(Map& map, std::mt19937& rng, const Rect& playZone);
    static void buildHouseWalls(Map& map, std::mt19937& rng, const Rect& playZone);
    static void addHousePaths(Map& map, std::mt19937& rng, const Rect& playZone);
    static void addHouseDoors(Map& map, std::mt19937& rng, const Rect& playZone);
    static void addHouseDecorations(Map& map, std::mt19937& rng, const Rect& playZone);
    static void addDecorations(Map& map, std::mt19937& rng, const Rect& playZone);
    static void addChests(Map& map, std::mt19937& rng, const Rect& playZone);

    static void buildCollision(Map& map);
};

#endif // OGNENNYOSTROV_MAPGENERATOR_H
