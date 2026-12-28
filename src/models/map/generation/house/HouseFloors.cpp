#include "models/map/MapGenerator.h"

#include "models/map/Tiles.h"
#include <algorithm>
#include <random>
#include <vector>

/** Chooses the place, the size and the role of each house, then draws its floor */

namespace {
    constexpr int GAP          = 2;   // tiles around a house
    constexpr int PATH_GAP     = 0;
    constexpr int EDGE_MARGIN  = 2;
    constexpr int STEP         = 2;   // houses are aligned on this grid
    constexpr int TRIES        = 150;
    constexpr int ALIGN_CHANCE = 35;   // percent, places a house next to another one

    constexpr int MIN_CAMP_SIZE = 16;
    constexpr int CAMP_RATIO = 90;   // percent of the zone used by the camp
    constexpr int FILL_PERCENT = 55;   // percent of the free tiles covered by houses
    constexpr int MAX_FAILS = 12;   // failures in a row before the camp is full

    constexpr int MAX_PATH_OVERLAP = 14;   // path tiles that one house can cover
    constexpr int CROSS_PERCENT   = 15;   // percent of the houses that can cover a path

    // Sizes with the walls for mess, storage and dorm
    constexpr int MIN_W[3] = { 10, 5, 6 };
    constexpr int MAX_W[3] = { 14, 8, 10 };
    constexpr int MIN_H[3] = { 7,  5, 5 };
    constexpr int MAX_H[3] = { 10, 7, 8 };

    constexpr int AVG_AREA[3] = { 100, 40, 52 };

    constexpr int CRACKED_PERCENT = 15;   // percent
}

void MapGenerator::buildHouseFloors(Map& map, std::mt19937& rng, const Rect& playZone) {
    enum Role { MESS = 0, STORAGE = 1, DORM = 2 };
    enum Cell { PATH = 1, RAIL = 2, HOUSE = 4 };

    map.houses.clear();

    int areaW = playZone.w - 2 * EDGE_MARGIN;
    int areaH = playZone.h - 2 * EDGE_MARGIN;
    if (areaW < MIN_CAMP_SIZE || areaH < MIN_CAMP_SIZE) return;

    int campW = std::min(areaW, std::max(MIN_CAMP_SIZE, areaW * CAMP_RATIO / 100));
    int campH = std::min(areaH, std::max(MIN_CAMP_SIZE, areaH * CAMP_RATIO / 100));

    std::uniform_int_distribution campXDist(0, areaW - campW);
    std::uniform_int_distribution campYDist(0, areaH - campH);
    int campX = playZone.x + EDGE_MARGIN + campXDist(rng);
    int campY = playZone.y + EDGE_MARGIN + campYDist(rng);

    std::vector<int> cell(playZone.w * playZone.h, 0);
    int freeCount = 0;

    for (int y = playZone.y; y < playZone.y + playZone.h; ++y) {
        for (int x = playZone.x; x < playZone.x + playZone.w; ++x) {
            int index = (y - playZone.y) * playZone.w + (x - playZone.x);

            if (!isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_1)) cell[index] |= PATH;
            if (!isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_2)) cell[index] |= RAIL;

            bool inCamp = x >= campX && x < campX + campW && y >= campY && y < campY + campH;
            if (inCamp && cell[index] == 0) ++freeCount;
        }
    }

    int pathCells = 0, railCells = 0;
    for (int c : cell) {
        if (c & PATH) ++pathCells;
        if (c & RAIL) ++railCells;
    }

    std::discrete_distribution rolePick({ 10.0, 25.0, 65.0 });

    int targetArea = freeCount * FILL_PERCENT / 100;
    std::vector<int> roles;
    roles.push_back(MESS);
    int area = AVG_AREA[MESS];
    while (area < targetArea) {
        int r = rolePick(rng);
        roles.push_back(r);
        area += AVG_AREA[r];
    }

    // Biggest houses first, they are the hardest to place
    std::stable_sort(roles.begin(), roles.end());

    // Houses already placed, the next ones can align with them
    std::vector<int> houseX, houseY, houseW, houseH, houseRole;
    std::vector<int> failedRoles;
    int countByRole[3] = { 0, 0, 0 };

    std::uniform_int_distribution percent(0, 99);
    std::uniform_int_distribution coin(0, 1);

    int crossCount  = 0;
    int crossBudget = 0;

    // The second pass tries the failed houses again and allows them to cover a path
    for (int pass = 0; pass < 2; ++pass) {
        const std::vector<int> list = (pass == 0) ? roles : failedRoles;
        const bool allowPath = (pass == 1);

        if (pass == 1) {
            crossBudget = 1 + static_cast<int>(houseX.size()) * CROSS_PERCENT / 100;
        }

        int fails = 0;

        for (int role : list) {
            if (pass == 0 && fails >= MAX_FAILS) break;

            std::uniform_int_distribution wDist(MIN_W[role], MAX_W[role]);
            std::uniform_int_distribution hDist(MIN_H[role], MAX_H[role]);
            bool placed = false;

            for (int attempt = 0; attempt < TRIES && !placed; ++attempt) {
                int w = wDist(rng);
                int h = hDist(rng);

                bool aligned = (pass == 1) || (!houseX.empty() && percent(rng) < ALIGN_CHANCE);
                if (aligned && houseX.empty()) break;

                int x, y;
                if (aligned) {
                    // Right side or bottom side of another house
                    std::uniform_int_distribution pickHouse(0, static_cast<int>(houseX.size()) - 1);
                    int k = pickHouse(rng);
                    if (coin(rng) == 0) {
                        x = houseX[k] + houseW[k] + GAP;
                        y = houseY[k];
                    } else {
                        x = houseX[k];
                        y = houseY[k] + houseH[k] + GAP;
                    }
                } else {
                    int rangeX = (campW - w) / STEP;
                    int rangeY = (campH - h) / STEP;
                    if (rangeX < 0 || rangeY < 0) continue;
                    std::uniform_int_distribution xDist(0, rangeX);
                    std::uniform_int_distribution yDist(0, rangeY);
                    x = campX + STEP * xDist(rng);
                    y = campY + STEP * yDist(rng);
                }

                // Has to stay inside the camp
                if (x < campX || y < campY) continue;
                if (x + w > campX + campW || y + h > campY + campH) continue;

                int flags = 0;
                int pathNear = 0;
                int pathTiles = 0;

                for (int yy = y - GAP; yy < y + h + GAP; ++yy) {
                    for (int xx = x - GAP; xx < x + w + GAP; ++xx) {
                        int c = cell[(yy - playZone.y) * playZone.w + (xx - playZone.x)];
                        flags |= (c & (RAIL | HOUSE));

                        bool inside = xx >= x && xx < x + w && yy >= y && yy < y + h;
                        bool near   = xx >= x - PATH_GAP && xx < x + w + PATH_GAP &&
                                      yy >= y - PATH_GAP && yy < y + h + PATH_GAP;

                        if (inside && (c & PATH)) ++pathTiles;
                        if (near && (c & PATH))   ++pathNear;
                    }
                }

                if (flags) continue;
                if (!allowPath && pathNear > 0) continue;
                if (pathTiles > MAX_PATH_OVERLAP) continue;
                if (pathTiles > 0 && crossCount >= crossBudget) continue;

                for (int yy = y; yy < y + h; ++yy) {
                    for (int xx = x; xx < x + w; ++xx) {
                        cell[(yy - playZone.y) * playZone.w + (xx - playZone.x)] |= HOUSE;
                    }
                }

                houseX.push_back(x);
                houseY.push_back(y);
                houseW.push_back(w);
                houseH.push_back(h);
                houseRole.push_back(role);
                ++countByRole[role];
                if (pathTiles > 0) ++crossCount;
                placed = true;
            }

            if (placed) fails = 0;
            else ++fails;

            if (!placed && pass == 0 && failedRoles.size() < 6) failedRoles.push_back(role);
        }
    }

    for (size_t k = 0; k < houseX.size(); ++k) {
        const int x = houseX[k];
        const int y = houseY[k];
        const int w = houseW[k];
        const int h = houseH[k];
        const bool isMess = (houseRole[k] == MESS);

        map.houses.push_back({
            .x = x, .y = y,
            .w = w, .h = h,
            .role = static_cast<GameMap::HouseRole>(houseRole[k])
        });

        for (int yy = y; yy < y + h; ++yy) {
            for (int xx = x; xx < x + w; ++xx) {
                GameMap::Tile tile = isMess ? Tiles::FLOOR_STONE_CROSS : Tiles::FLOOR_STONE_TILES;
                if (!isMess && percent(rng) < CRACKED_PERCENT) tile = Tiles::FLOOR_STONE_CRACKED;
                addTile(map, xx, yy, tile, GameMap::ZIndex::LAYER_1);
            }
        }

        // A square house with an odd size has a real center tile
        if (w == h && w % 2 == 1) {
            addTile(map, x + w / 2, y + h / 2, Tiles::FLOOR_STONE_PATTERN, GameMap::ZIndex::LAYER_1);
        }
    }
}
