#ifndef OGNENNYOSTROV_TILE_H
#define OGNENNYOSTROV_TILE_H

#include "models/map/Hitbox.h"
#include <vector>

/** Data of the map, filled by MapGenerator */

namespace GameMap {
    // Position of a tile in map.png
    struct Texture {
        int col = 0;
        int row = 0;

        explicit constexpr Texture(const int col = 0, const int row = 0) {
            this->col = col;
            this->row = row;
        }
    };

    bool sameTexture(const Texture& a, const Texture& b);

    namespace ZIndex {
        inline constexpr int LAYER_0 = 0;
        inline constexpr int LAYER_1 = 10;
        inline constexpr int LAYER_2 = 20;
        inline constexpr int LAYER_3 = 30;
    }

    struct Modifier {
        float offsetX = 0.f;
        float offsetY = 0.f;
        float scale   = 1.f;
        int rotation  = 0;   // degrees
    };

    struct Tile {
        Texture texture = Texture();
        int zIndex = ZIndex::LAYER_0;
        Modifier modifier;

        explicit constexpr Tile(
            const Texture texture = Texture(),
            const int zIndex = ZIndex::LAYER_0,
            const Modifier modifier = Modifier()
        ) {
            this->texture = texture;
            this->zIndex = zIndex;
            this->modifier = modifier;
        }
    };

    // Circle where a character is hidden, like a bush
    struct HideZone {
        float x = 0.f;
        float y = 0.f;
        float radius = 0.f;
    };

    enum class HouseRole { Mess, Storage, Dorm };

    struct HouseInfo {
        int x = 0;
        int y = 0;
        int w = 0;
        int h = 0;
        HouseRole role = HouseRole::Dorm;
    };

    struct Chest {
        int x = 0;
        int y = 0;
        int weapon = -1;   // index in the list of all weapons
        int tier = 0;   // 0 is common, 1 is rare, 2 is epic
        bool opened = false;
    };

    struct SpawnPoint {
        int x = 0;
        int y = 0;
    };
}

struct MapCell {
    [[nodiscard]] bool isWalkable() const { return hitboxes.empty(); }

    std::vector<GameMap::Tile> layers;

    std::vector<Hitbox::Polygon> hitboxes;
    std::vector<GameMap::HideZone> hideZones;
};

struct Map {
    int height = 0;
    int width = 0;

    std::vector<std::vector<MapCell>> cells;
    std::vector<GameMap::HouseInfo> houses;
    std::vector<GameMap::Chest> chests;
    std::vector<GameMap::SpawnPoint> spawns;
};

#endif // OGNENNYOSTROV_TILE_H
