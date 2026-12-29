#include "models/map/MapGenerator.h"

#include "models/map/Tiles.h"
#include <algorithm>
#include <random>
#include <vector>

/** Builds one closed loop of rails */

namespace {
    constexpr int WIDTH_MIN = 10;
    constexpr int WIDTH_MAX = 20;
    constexpr int MARGIN    = 4;
    constexpr int COVERAGE  = 80;   // percent of the nodes that are used
}

void MapGenerator::addRailPaths(Map& map, std::mt19937& rng, const Rect& playZone) {
    enum Direction {
        UP = 1,
        RIGHT = 2,
        DOWN = 4,
        LEFT = 8
    };

    std::uniform_int_distribution widthDist(WIDTH_MIN, WIDTH_MAX);

    // Random widths until the zone is full, pos 0 is for x and pos 1 for y
    std::vector<int> pos[2];
    int size[2] = { playZone.w - 1 - 2 * MARGIN, playZone.h - 1 - 2 * MARGIN };

    for (int axis = 0; axis < 2; ++axis) {
        std::vector<int> widths;
        int total = 0;
        while (true) {
            int width = widthDist(rng);
            if (total + width > size[axis]) break;
            total += width;
            widths.push_back(width);
        }

        // An odd count is needed, links and nodes come one after the other
        if (widths.size() % 2 == 0 && !widths.empty()) {
            total -= widths.back();
            widths.pop_back();
        }
        if (widths.size() < 3) return;

        // The space left is shared between the widths
        int leftover = size[axis] - total;
        for (int i = 0; i < leftover; ++i) {
            widths[i % widths.size()] += 1;
        }

        int sum = 0;
        pos[axis].push_back(0);
        for (int width : widths) {
            sum += width;
            pos[axis].push_back(sum);
        }
    }

    int gw = static_cast<int>(pos[0].size()) - 1;
    int gh = static_cast<int>(pos[1].size()) - 1;
    int nw = (gw + 1) / 2;
    int nh = (gh + 1) / 2;

    int ox = playZone.x + MARGIN;
    int oy = playZone.y + MARGIN;

    // Random tree built with a depth first search, like a maze
    int pw = gw + 2;
    std::vector<int> solid(pw * (gh + 2), 0);
    std::vector<int> visited(nw * nh, 0);
    std::vector<int> stackI, stackJ;

    int target = std::max(2, nw * nh * COVERAGE / 100);
    int visitedCount = 1;

    std::uniform_int_distribution<int> startI(0, nw - 1);
    std::uniform_int_distribution<int> startJ(0, nh - 1);
    int si = startI(rng);
    int sj = startJ(rng);

    visited[sj * nw + si] = 1;
    solid[(2 * sj + 1) * pw + (2 * si + 1)] = 1;
    stackI.push_back(si);
    stackJ.push_back(sj);

    while (!stackI.empty() && visitedCount < target) {
        int i = stackI.back();
        int j = stackJ.back();

        int candI[4], candJ[4];
        int count = 0;
        for (int k = 0; k < 4; ++k) {
            constexpr int DJ[4] = {0, 0, 1, -1};
            constexpr int DI[4] = {1, -1, 0, 0};
            int ni = i + DI[k];
            int nj = j + DJ[k];

            if (ni >= 0 && nj >= 0 && ni < nw && nj < nh && visited[nj * nw + ni] == 0) {
                candI[count] = ni;
                candJ[count] = nj;
                ++count;
            }
        }

        if (count == 0) {
            stackI.pop_back();
            stackJ.pop_back();
            continue;
        }

        std::uniform_int_distribution<int> pick(0, count - 1);
        int c = pick(rng);
        int ni = candI[c];
        int nj = candJ[c];

        // Nodes are on odd tiles and the link is between two nodes
        visited[nj * nw + ni] = 1;
        ++visitedCount;
        solid[(2 * nj + 1) * pw + (2 * ni + 1)] = 1;
        solid[(j + nj + 1) * pw + (i + ni + 1)] = 1;
        stackI.push_back(ni);
        stackJ.push_back(nj);
    }

    // Walks around the tree, each corner points to the next one
    int vw = gw + 1;
    std::vector<int> nextCorner(vw * (gh + 1), -1);

    for (int cy = 0; cy < gh; ++cy) {
        for (int cx = 0; cx < gw; ++cx) {
            if (solid[(cy + 1) * pw + (cx + 1)] == 0) continue;

            int up    = solid[cy * pw + (cx + 1)];
            int down  = solid[(cy + 2) * pw + (cx + 1)];
            int left  = solid[(cy + 1) * pw + cx];
            int right = solid[(cy + 1) * pw + (cx + 2)];

            if (up == 0)    nextCorner[cy * vw + cx]             = cy * vw + (cx + 1);
            if (right == 0) nextCorner[cy * vw + (cx + 1)]       = (cy + 1) * vw + (cx + 1);
            if (down == 0)  nextCorner[(cy + 1) * vw + (cx + 1)] = (cy + 1) * vw + cx;
            if (left == 0)  nextCorner[(cy + 1) * vw + cx]       = cy * vw + cx;
        }
    }

    int start = -1;
    for (int v = 0; v < static_cast<int>(nextCorner.size()); ++v) {
        if (nextCorner[v] >= 0) {
            start = v;
            break;
        }
    }
    if (start < 0) return;

    // Tiles of the loop in order
    std::vector<int> cellsX, cellsY;
    int v = start;
    do {
        int nv = nextCorner[v];

        int sx = ox + pos[0][v % vw];
        int sy = oy + pos[1][v / vw];
        int ex = ox + pos[0][nv % vw];
        int ey = oy + pos[1][nv / vw];

        int dx = (ex > sx) - (ex < sx);
        int dy = (ey > sy) - (ey < sy);

        while (sx != ex || sy != ey) {
            cellsX.push_back(sx);
            cellsY.push_back(sy);
            sx += dx;
            sy += dy;
        }
        v = nv;
    } while (v != start);

    // The two neighbors give the shape and the rotation of each tile
    int n = static_cast<int>(cellsX.size());
    for (int i = 0; i < n; ++i) {
        int cx = cellsX[i];
        int cy = cellsY[i];

        int neighX[2] = { cellsX[(i + n - 1) % n], cellsX[(i + 1) % n] };
        int neighY[2] = { cellsY[(i + n - 1) % n], cellsY[(i + 1) % n] };

        int mask = 0;
        for (int k = 0; k < 2; ++k) {
            if (neighX[k] > cx)      mask |= RIGHT;
            else if (neighX[k] < cx) mask |= LEFT;
            else if (neighY[k] > cy) mask |= DOWN;
            else                     mask |= UP;
        }

        GameMap::Tile tile;
        switch (mask) {
            case UP | DOWN:    tile = Tiles::RAIL_STRAIGHT; tile.modifier.rotation = 0;   break;
            case LEFT | RIGHT: tile = Tiles::RAIL_STRAIGHT; tile.modifier.rotation = 90;  break;
            case RIGHT | DOWN: tile = Tiles::RAIL_CURVE;    tile.modifier.rotation = 0;   break;
            case LEFT | DOWN:  tile = Tiles::RAIL_CURVE;    tile.modifier.rotation = 90;  break;
            case LEFT | UP:    tile = Tiles::RAIL_CURVE;    tile.modifier.rotation = 180; break;
            case RIGHT | UP:   tile = Tiles::RAIL_CURVE;    tile.modifier.rotation = 270; break;
            default: continue;
        }
        addTile(map, cx, cy, tile, GameMap::ZIndex::LAYER_2);
    }
}
