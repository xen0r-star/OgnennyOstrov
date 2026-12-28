#include "models/map/MapGenerator.h"

#include "models/map/Tiles.h"
#include <algorithm>
#include <iterator>
#include <random>
#include <vector>

/** Fills the big empty areas with stone floor */

namespace {
    constexpr int CLEARANCE   = 1;   // around paths, rails and houses
    constexpr int FIELD_GAP   = 1;   // between two stone zones
    constexpr int EDGE_MARGIN = 1;
    constexpr int BIG_PERCENT = 100;   // 100 only keeps the biggest size that fits

    struct Size { int w, h; };
    constexpr Size SIZES[] = {
        { .w = 10, .h = 8 },
        { .w = 8, .h = 10 },
        { .w = 8, .h = 6 },
        { .w = 6, .h = 8 },
        { .w = 6, .h = 5 },
        { .w = 5, .h = 6 },
    };
}

void MapGenerator::buildStoneZones(Map& map, std::mt19937& rng, const Rect& playZone) {
    constexpr int SIZE_COUNT = std::size(SIZES);

    const int W = playZone.w;
    const int H = playZone.h;
    auto idx = [&](const int x, const int y) { return (y - playZone.y) * W + (x - playZone.x); };

    std::vector<char> obstacle(W * H, 0);
    for (int y = playZone.y; y < playZone.y + H; ++y) {
        for (int x = playZone.x; x < playZone.x + W; ++x) {
            if (!isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_1) ||
                !isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_2) ||
                !isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_3)) {
                obstacle[idx(x, y)] = 1;
            }
        }
    }

    // Tiles where a stone zone cannot go, with a margin around the obstacles
    std::vector<char> blocked(W * H, 0);
    for (int y = playZone.y; y < playZone.y + H; ++y) {
        for (int x = playZone.x; x < playZone.x + W; ++x) {
            if (x < playZone.x + EDGE_MARGIN || x >= playZone.x + W - EDGE_MARGIN ||
                y < playZone.y + EDGE_MARGIN || y >= playZone.y + H - EDGE_MARGIN) {
                blocked[idx(x, y)] = 1;
            }
            if (!obstacle[idx(x, y)]) continue;

            for (int dy = -CLEARANCE; dy <= CLEARANCE; ++dy) {
                for (int dx = -CLEARANCE; dx <= CLEARANCE; ++dx) {
                    const int nx = x + dx;
                    const int ny = y + dy;
                    if (nx < playZone.x || ny < playZone.y ||
                        nx >= playZone.x + W || ny >= playZone.y + H) continue;
                    blocked[idx(nx, ny)] = 1;
                }
            }
        }
    }

    auto canPlace = [&](const int x, const int y, const int w, const int h) {
        if (x + w > playZone.x + W || y + h > playZone.y + H) return false;
        for (int yy = y; yy < y + h; ++yy) {
            for (int xx = x; xx < x + w; ++xx) {
                if (blocked[idx(xx, yy)]) return false;
            }
        }
        return true;
    };

    for (int y = playZone.y; y < playZone.y + H; ++y) {
        for (int x = playZone.x; x < playZone.x + W; ++x) {
            if (blocked[idx(x, y)]) continue;

            // Every size that fits with its top left corner here
            Size fit[SIZE_COUNT];
            int fitCount = 0;
            int bestArea = 0;
            for (const Size& s : SIZES) {
                if (!canPlace(x, y, s.w, s.h)) continue;
                fit[fitCount++] = s;
                bestArea = std::max(bestArea, s.w * s.h);
            }
            if (fitCount == 0) continue;

            // Random pick between the biggest ones
            Size pool[SIZE_COUNT];
            int poolCount = 0;
            for (int i = 0; i < fitCount; ++i) {
                if (fit[i].w * fit[i].h * 100 >= bestArea * BIG_PERCENT) pool[poolCount++] = fit[i];
            }
            std::uniform_int_distribution pick(0, poolCount - 1);
            const auto [w, h] = pool[pick(rng)];

            for (int yy = y; yy < y + h; ++yy) {
                for (int xx = x; xx < x + w; ++xx) {
                    addTile(map, xx, yy, Tiles::FLOOR_STONE_PLAIN, GameMap::ZIndex::LAYER_0);
                }
            }

            for (int yy = y - FIELD_GAP; yy < y + h + FIELD_GAP; ++yy) {
                for (int xx = x - FIELD_GAP; xx < x + w + FIELD_GAP; ++xx) {
                    if (xx < playZone.x || yy < playZone.y ||
                        xx >= playZone.x + W || yy >= playZone.y + H) continue;
                    blocked[idx(xx, yy)] = 1;
                }
            }
        }
    }
}
