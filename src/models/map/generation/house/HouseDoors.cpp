#include "models/map/MapGenerator.h"

#include "models/map/Tiles.h"
#include <random>
#include <vector>

/** Puts a door where a path arrives, or a random one if no path touches the house */

namespace {
    constexpr int ROT_TOP    = 0;
    constexpr int ROT_RIGHT  = 90;
    constexpr int ROT_BOTTOM = 180;
    constexpr int ROT_LEFT   = 270;

    // Percent chance of each door, in the same order
    constexpr GameMap::Tile DOOR_TILES[] = {
        Tiles::WALL_DOORWAY_OPEN,
        Tiles::WALL_DOOR_FRAME,
        Tiles::WALL_DOORWAY_CLOSE,
        Tiles::WALL_BROKEN_DOOR,
    };

    std::discrete_distribution doorPick({ 10.0, 0.0, 80.0, 10.0 });
}

void MapGenerator::addHouseDoors(Map& map, std::mt19937& rng, const Rect& playZone) {
    enum Direction {
        UP = 1,
        RIGHT = 2,
        DOWN = 4,
        LEFT = 8
    };

    const int W = playZone.w;
    const int H = playZone.h;
    auto idx = [&](const int x, const int y) { return (y - playZone.y) * W + (x - playZone.x); };
    auto inZone = [&](const int x, const int y) {
        return x >= playZone.x && y >= playZone.y && x < playZone.x + W && y < playZone.y + H;
    };

    std::vector<char> inHouse(W * H, 0);
    for (const GameMap::HouseInfo& hs : map.houses) {
        for (int yy = hs.y; yy < hs.y + hs.h; ++yy) {
            for (int xx = hs.x; xx < hs.x + hs.w; ++xx) {
                if (inZone(xx, yy)) inHouse[idx(xx, yy)] = 1;
            }
        }
    }
    auto isHouse = [&](const int x, const int y) { return inZone(x, y) && inHouse[idx(x, y)]; };

    // Directions where the path of this tile continues
    auto connections = [&](const GameMap::Tile& t) -> int {
        const int rot = ((t.modifier.rotation % 360) + 360) % 360;
        auto is = [&](const GameMap::Tile& other) { return sameTexture(t.texture, other.texture); };

        if (is(Tiles::PATH_STRAIGHT_1) || is(Tiles::PATH_STRAIGHT_2) || is(Tiles::PATH_STRAIGHT_1_TO_2)) {
            return (rot % 180 == 0) ? (UP | DOWN) : (LEFT | RIGHT);
        }
        if (is(Tiles::PATH_CURVE_1) || is(Tiles::PATH_CURVE_2)) {
            switch (rot) {
                case 0:   return RIGHT | DOWN;
                case 90:  return LEFT | DOWN;
                case 180: return LEFT | UP;
                default:  return RIGHT | UP;
            }
        }
        if (is(Tiles::PATH_T_JUNCTION)) {
            int missing = RIGHT;
            if (rot == 0)        missing = DOWN;
            else if (rot == 90)  missing = LEFT;
            else if (rot == 180) missing = UP;
            return (UP | RIGHT | DOWN | LEFT) & ~missing;
        }

        if (is(Tiles::PATH_CROSSROADS)) return UP | RIGHT | DOWN | LEFT;

        if (is(Tiles::PATH_END)) {
            switch (rot) {
                case 0:   return UP;
                case 90:  return RIGHT;
                case 180: return DOWN;
                default:  return LEFT;
            }
        }
        return 0;
    };

    auto pathOpenings = [&](const int x, const int y) {
        if (!inZone(x, y)) return 0;
        int mask = 0;
        for (const GameMap::Tile& t : map.cells[y][x].layers) {
            if (t.zIndex == GameMap::ZIndex::LAYER_1) mask |= connections(t);
        }
        return mask;
    };

    struct Candidate { int wx, wy, rotation; bool connected; bool outsideFree; };

    for (const GameMap::HouseInfo& house : map.houses) {
        const int x = house.x;
        const int y = house.y;
        const int w = house.w;
        const int h = house.h;
        if (w < 3 || h < 3) continue;

        std::vector<Candidate> candidates;

        // wx and wy are on the wall, ox and oy just outside, toward goes from outside to the wall
        auto addCandidate = [&](const int wx, const int wy, const int ox, const int oy,
                                const int toward, const int rotation) {
            const bool connected   = (pathOpenings(ox, oy) & toward) != 0;
            const bool outsideFree = inZone(ox, oy) && !isHouse(ox, oy);
            candidates.push_back({ wx, wy, rotation, connected, outsideFree });
        };

        for (int i = 1; i < w - 1; ++i) {
            addCandidate(x + i, y,         x + i, y - 1, DOWN, ROT_TOP);
            addCandidate(x + i, y + h - 1, x + i, y + h, UP,   ROT_BOTTOM);
        }
        for (int j = 1; j < h - 1; ++j) {
            addCandidate(x,         y + j, x - 1, y + j, RIGHT, ROT_LEFT);
            addCandidate(x + w - 1, y + j, x + w, y + j, LEFT,  ROT_RIGHT);
        }

        auto placeDoor = [&](const Candidate& c) {
            GameMap::Tile tile = DOOR_TILES[doorPick(rng)];
            tile.modifier.rotation = c.rotation;
            addTile(map, c.wx, c.wy, tile, GameMap::ZIndex::LAYER_2);
        };

        int placed = 0;
        for (const Candidate& c : candidates) {
            if (!c.connected) continue;
            placeDoor(c);
            ++placed;
        }

        if (placed == 0) {
            std::vector<int> free;
            for (int k = 0; k < static_cast<int>(candidates.size()); ++k) {
                if (candidates[k].outsideFree) free.push_back(k);
            }
            if (!free.empty()) {
                std::uniform_int_distribution<int> pick(0, static_cast<int>(free.size()) - 1);
                placeDoor(candidates[free[pick(rng)]]);
            }
        }
    }
}
