#include "models/map/MapGenerator.h"

#include "models/map/Tiles.h"
#include <random>
#include <vector>

/** Walls, windows and weak walls around the houses */

namespace {
    constexpr int WINDOW_PERCENT = 30;
    constexpr int WEAK_PERCENT   = 4;
    constexpr int CORNER_RESERVE = 2;   // tiles without windows next to a corner, a door can go there
    constexpr int WINDOW_SPACING = 2;   // solid walls between two windows

    constexpr int ROT_TOP    = 0;
    constexpr int ROT_RIGHT  = 90;
    constexpr int ROT_BOTTOM = 180;
    constexpr int ROT_LEFT   = 270;

    constexpr int ROT_CORNER_TOP_LEFT     = 0;
    constexpr int ROT_CORNER_TOP_RIGHT    = 90;
    constexpr int ROT_CORNER_BOTTOM_RIGHT = 180;
    constexpr int ROT_CORNER_BOTTOM_LEFT  = 270;
}

void MapGenerator::buildHouseWalls(Map& map, std::mt19937& rng, const Rect& playZone) {
    (void)playZone;

    auto putWall = [&](const int x, const int y, GameMap::Tile tile, const int rotation) {
        tile.modifier.rotation = rotation;
        addTile(map, x, y, tile, GameMap::ZIndex::LAYER_2);
    };

    std::uniform_int_distribution<int> percent(0, 99);

    auto pickStraight = [&](const int index, const int len, int& lastWindow) {
        const bool windowAllowed =
            index >= CORNER_RESERVE && index <= len - 1 - CORNER_RESERVE &&
            index - lastWindow > WINDOW_SPACING;

        if (windowAllowed && percent(rng) < WINDOW_PERCENT) {
            lastWindow = index;
            return Tiles::WALL_WINDOWS;
        }
        if (percent(rng) < WEAK_PERCENT) return Tiles::WALL_WEAK;
        return Tiles::WALL_STRAIGHT;
    };

    for (const GameMap::HouseInfo& house : map.houses) {
        const int x = house.x;
        const int y = house.y;
        const int w = house.w;
        const int h = house.h;
        if (w < 3 || h < 3) continue;

        putWall(x,         y,         Tiles::WALL_CORNER_OUTER, ROT_CORNER_TOP_LEFT);
        putWall(x + w - 1, y,         Tiles::WALL_CORNER_OUTER, ROT_CORNER_TOP_RIGHT);
        putWall(x + w - 1, y + h - 1, Tiles::WALL_CORNER_OUTER, ROT_CORNER_BOTTOM_RIGHT);
        putWall(x,         y + h - 1, Tiles::WALL_CORNER_OUTER, ROT_CORNER_BOTTOM_LEFT);

        int lastTop = -100, lastBottom = -100;
        for (int i = 1; i < w - 1; ++i) {
            putWall(x + i, y,         pickStraight(i, w, lastTop),    ROT_TOP);
            putWall(x + i, y + h - 1, pickStraight(i, w, lastBottom), ROT_BOTTOM);
        }

        int lastLeft = -100, lastRight = -100;
        for (int j = 1; j < h - 1; ++j) {
            putWall(x,         y + j, pickStraight(j, h, lastLeft),  ROT_LEFT);
            putWall(x + w - 1, y + j, pickStraight(j, h, lastRight), ROT_RIGHT);
        }
    }
}
