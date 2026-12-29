#include "models/map/MapGenerator.h"

#include "models/map/Tiles.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

/** Campfires, trees, bushes and grass tufts on the free grass */

namespace {
    constexpr double TREE_PERCENT = 1.5;
    constexpr double BUSH_PERCENT = 5.0;
    constexpr double TUFT_PERCENT = 12.0;

    constexpr int CAMPFIRE_MIN       = 1;
    constexpr int CAMPFIRE_MAX       = 3;
    constexpr int CAMPFIRE_CLEARANCE = 2;
    constexpr int CAMPFIRE_MIN_DIST  = 12;   // in tiles
    constexpr int CAMPFIRE_TRIES     = 500;

    constexpr int BIG_CLEARANCE = 1;

    struct Style {
        GameMap::Tile tile;
        float offset = 0.f;
        float scaleMin = 1.f;
        float scaleMax = 1.f;
        bool big = false;
        int layer = GameMap::ZIndex::LAYER_1;
    };

    constexpr Style CAMPFIRE {
        .tile = Tiles::PROP_CAMPFIRE,
        .offset = 6.f,
        .scaleMin = 0.9f,
        .scaleMax = 1.1f,
        .big = true,
        .layer = GameMap::ZIndex::LAYER_1
    };

    constexpr Style TREE {
        .tile = Tiles::PROP_TREE,
        .offset = 12.f,
        .scaleMin = 1.5f,
        .scaleMax = 2.0f,
        .big = true,
        .layer = GameMap::ZIndex::LAYER_2
    };

    constexpr Style BUSH {
        .tile = Tiles::PROP_BUSH,
        .offset = 16.f,
        .scaleMin = 0.8f,
        .scaleMax = 1.3f,
        .big = false,
        .layer = GameMap::ZIndex::LAYER_1
    };

    constexpr Style TUFT {
        .tile = Tiles::PROP_GRASS_TUFT,
        .offset = 20.f,
        .scaleMin = 0.7f,
        .scaleMax = 1.2f,
        .big = false,
        .layer = GameMap::ZIndex::LAYER_1
    };
}

void MapGenerator::addDecorations(Map& map, std::mt19937& rng, const Rect& playZone) {
    const int W = playZone.w;
    const int H = playZone.h;
    auto idx = [&](const int x, const int y) { return (y - playZone.y) * W + (x - playZone.x); };
    auto inZone = [&](const int x, const int y) {
        return x >= playZone.x && y >= playZone.y && x < playZone.x + W && y < playZone.y + H;
    };

    auto isGrass = [&](const int x, const int y) {
        for (const GameMap::Tile& t : map.cells[y][x].layers) {
            if (t.zIndex == GameMap::ZIndex::LAYER_0 && sameTexture(t.texture, Tiles::GROUND_GRASS.texture)) return true;
        }
        return false;
    };

    auto isEmpty = [&](const int x, const int y) {
        return isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_1) &&
               isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_2) &&
               isTileEmpty(map, x, y, GameMap::ZIndex::LAYER_3);
    };

    std::vector<char> big(W * H, 0);   // trees and campfires already placed

    auto roomForBig = [&](const int x, const int y, const int radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                const int nx = x + dx;
                const int ny = y + dy;
                if (!inZone(nx, ny)) continue;
                if (!isEmpty(nx, ny) || big[idx(nx, ny)]) return false;
            }
        }
        return true;
    };

    std::uniform_real_distribution roll(0.0, 100.0);
    std::uniform_int_distribution  angle(0, 3);
    std::uniform_real_distribution unit(-1.f, 1.f);
    std::uniform_real_distribution unit01(0.f, 1.f);

    auto place = [&](const Style& style, const int x, const int y) {
        GameMap::Tile tile = style.tile;
        tile.modifier.rotation = angle(rng) * 90;
        tile.modifier.offsetX  = unit(rng) * style.offset;
        tile.modifier.offsetY  = unit(rng) * style.offset;
        tile.modifier.scale    = style.scaleMin + unit01(rng) * (style.scaleMax - style.scaleMin);
        addTile(map, x, y, tile, style.layer);
        if (style.big) big[idx(x, y)] = 1;
    };

    int campfireCount = 0;

    // Campfires
    std::uniform_int_distribution wantedDist(CAMPFIRE_MIN, CAMPFIRE_MAX);
    std::uniform_int_distribution randX(playZone.x, playZone.x + W - 1);
    std::uniform_int_distribution randY(playZone.y, playZone.y + H - 1);
    std::vector<int> fireX, fireY;
    const int wanted = wantedDist(rng);

    for (int attempt = 0; attempt < CAMPFIRE_TRIES && campfireCount < wanted; ++attempt) {
        const int x = randX(rng);
        const int y = randY(rng);
        if (!isGrass(x, y) || !isEmpty(x, y) || !roomForBig(x, y, CAMPFIRE_CLEARANCE)) continue;

        bool farEnough = true;
        for (size_t k = 0; k < fireX.size(); ++k) {
            if (std::max(std::abs(x - fireX[k]), std::abs(y - fireY[k])) < CAMPFIRE_MIN_DIST) {
                farEnough = false;
                break;
            }
        }
        if (!farEnough) continue;

        place(CAMPFIRE, x, y);
        fireX.push_back(x);
        fireY.push_back(y);
        ++campfireCount;
    }

    // Trees, bushes and tufts
    for (int y = playZone.y; y < playZone.y + H; ++y) {
        for (int x = playZone.x; x < playZone.x + W; ++x) {
            if (!isGrass(x, y) || !isEmpty(x, y)) continue;

            const double r = roll(rng);
            const Style* style = nullptr;
            double limit = TREE_PERCENT;
            if (r < limit)                              style = &TREE;
            else if (r < (limit += BUSH_PERCENT))        style = &BUSH;
            else if (r < (limit += TUFT_PERCENT))        style = &TUFT;
            if (!style) continue;

            if (style->big && !roomForBig(x, y, BIG_CLEARANCE)) continue;

            place(*style, x, y);
        }
    }
}
