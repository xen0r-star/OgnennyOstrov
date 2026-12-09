#ifndef OGNENNYOSTROV_TILE_H
#define OGNENNYOSTROV_TILE_H

#include <vector>
#include "models/map/Hitbox.h"

namespace GameMap {
    struct Texture {
        int col = 0;
        int row = 0;

        explicit constexpr Texture(const int col = 0, const int row = 0) {
            this->col = col;
            this->row = row;
        }
    };

    namespace ZIndex {
        inline constexpr int Layer0 = 0;
        inline constexpr int Layer1 = 10;
        inline constexpr int Layer2 = 20;
        inline constexpr int Layer3 = 30;
    }

    struct Modifier {
        float offsetX = 0.f;
        float offsetY = 0.f;
        float scale   = 1.f;
        int rotation  = 0;
    };

    struct Tile {
        Texture texture = Texture();
        int zIndex = ZIndex::Layer0;
        Modifier modifier;

        explicit constexpr Tile(
            const Texture texture = Texture(),
            const int zIndex = ZIndex::Layer0,
            const Modifier modifier = Modifier()
        ) {
            this->texture = texture;
            this->zIndex = zIndex;
            this->modifier = modifier;
        }
    };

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
        int weapon = -1 ;
        int tier = 0 ; // palier 0 = commun , 1 = rare , 2 epique
        bool opened = false;
    };

    struct SpawnPoint {
        int x = 0;
        int y = 0;
    };
}

struct MapCell {
    std::vector<GameMap::Tile> layers;

    std::vector<Hitbox::Polygon> hitboxes;    // shapes that block movement (in pixels, world coordinates)
    std::vector<GameMap::HideZone> hideZones; // bushes: the player is hidden inside these circles
};

struct Map {
    int height = 0;
    int width = 0;

    std::vector<std::vector<MapCell>> cells = std::vector<std::vector<MapCell>>();
    std::vector<GameMap::HouseInfo> houses = std::vector<GameMap::HouseInfo>();
    std::vector<GameMap::Chest> chests = std::vector<GameMap::Chest>();
    std::vector<GameMap::SpawnPoint> spawns = std::vector<GameMap::SpawnPoint>();
};

#endif // OGNENNYOSTROV_TILE_H
