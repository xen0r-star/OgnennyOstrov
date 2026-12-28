#include "models/map/MapGenerator.h"

#include "core/Config.h"
#include "models/map/Tiles.h"
#include "utils/Geometry.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <utility>

/** Turns the tiles into hitboxes with the shapes of tiles.json */

namespace {
    using json = nlohmann::json;

    // Shapes of each tile by column and row, their points go from 0 to 1
    using HitboxLibrary = std::map<std::pair<int, int>, std::vector<Hitbox::Polygon>>;

    constexpr auto HITBOX_FILE = "assets/hitboxes/tiles.json";
    constexpr float BUSH_HIDE_RADIUS = TILE_SIZE * 0.4f;

    HitboxLibrary loadHitboxes() {
        HitboxLibrary library;

        std::ifstream file(HITBOX_FILE);
        if (!file) {
            std::cerr << "Failed to load " << HITBOX_FILE << "\n";
            return library;
        }

        try {
            const json data = json::parse(file);

            for (const auto& tile : data.at("tiles")) {
                std::vector<Hitbox::Polygon> polygons;

                for (const auto& hitbox : tile.at("hitboxes")) {
                    Hitbox::Polygon polygon;
                    for (const auto& point : hitbox.at("points")) {
                        polygon.points.emplace_back(point.at(0).get<float>(), point.at(1).get<float>());
                    }
                    polygons.push_back(polygon);
                }

                library[{tile.at("col").get<int>(), tile.at("row").get<int>()}] = polygons;
            }
        } catch (const json::exception& error) {
            std::cerr << "Invalid " << HITBOX_FILE << ": " << error.what() << "\n";
        }
        return library;
    }

    sf::Vector2f toWorld(const sf::Vector2f& point, const GameMap::Tile& tile, const int cellX, const int cellY) {
        const auto& [offsetX, offsetY, scale, rotation] = tile.modifier;
        constexpr float HALF = TILE_SIZE / 2.f;

        const float x = (point.x * TILE_SIZE - HALF) * scale;
        const float y = (point.y * TILE_SIZE - HALF) * scale;

        const float angle = static_cast<float>(rotation) * PI / 180.f;
        const float rotatedX = x * std::cos(angle) - y * std::sin(angle);
        const float rotatedY = x * std::sin(angle) + y * std::cos(angle);

        return {
            static_cast<float>(cellX * TILE_STEP) + HALF + offsetX + rotatedX,
            static_cast<float>(cellY * TILE_STEP) + HALF + offsetY + rotatedY
        };
    }
}

void MapGenerator::buildCellCollision(Map& map, const int x, const int y) {
    static const HitboxLibrary library = loadHitboxes();

    MapCell& cell = map.cells[y][x];
    cell.hitboxes.clear();
    cell.hideZones.clear();

    for (const GameMap::Tile& tile : cell.layers) {
        if (sameTexture(tile.texture, Tiles::PROP_BUSH.texture)) {
            const sf::Vector2f center = toWorld({0.5f, 0.5f}, tile, x, y);
            cell.hideZones.push_back({center.x, center.y, BUSH_HIDE_RADIUS * tile.modifier.scale});
            continue;
        }

        const auto found = library.find({tile.texture.col, tile.texture.row});
        if (found == library.end()) continue;

        for (const Hitbox::Polygon& shape : found->second) {
            Hitbox::Polygon polygon;
            for (const sf::Vector2f& point : shape.points) {
                polygon.points.push_back(toWorld(point, tile, x, y));
            }
            cell.hitboxes.push_back(polygon);
        }
    }
}

void MapGenerator::buildCollision(Map& map) {
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            buildCellCollision(map, x, y);
        }
    }
}
