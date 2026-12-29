#include "views/MapView.h"

#include "core/Config.h"
#include "models/map/Tiles.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
    constexpr int TEXTURE_TILE_SIZE = 384;
    constexpr float TEXTURE_SCALE = static_cast<float>(TILE_SIZE) / TEXTURE_TILE_SIZE;
    constexpr int VISIBLE_MARGIN = 2;   // tiles drawn outside of the screen

    bool staysUnderPlayer(const GameMap::Tile& tile) {
        const auto same = [&](const GameMap::Tile& other) { return sameTexture(tile.texture, other.texture); };

        return same(Tiles::RAIL_STRAIGHT) || same(Tiles::RAIL_CURVE) || same(Tiles::RAIL_CROSSROADS) ||
               same(Tiles::WALL_DOORWAY_OPEN) || same(Tiles::WALL_DOORWAY_CLOSE) ||
               same(Tiles::WALL_DOOR_FRAME) || same(Tiles::WALL_BROKEN_DOOR);
    }

    bool isBush(const GameMap::Tile& tile) {
        return sameTexture(tile.texture, Tiles::PROP_BUSH.texture);
    }
}

MapView::MapView() {
    if (!m_texture.loadFromFile("assets/textures/map.png")) {
        std::cerr << "Failed to load assets/textures/map.png\n";
        return;
    }

    m_texture.setSmooth(true);
}

void MapView::drawGround(sf::RenderWindow& window, const Map& map) const {
    drawPass(window, map, GameMap::ZIndex::LAYER_0, Filter::All);
    // The bushes go above the grass tufts
    drawPass(window, map, GameMap::ZIndex::LAYER_1, Filter::NoBush);
    drawPass(window, map, GameMap::ZIndex::LAYER_1, Filter::BushOnly);
    // Rails and doors share their layer with the walls but stay under the player
    drawPass(window, map, GameMap::ZIndex::LAYER_2, Filter::RailOnly);
}

void MapView::drawOverlay(sf::RenderWindow& window, const Map& map) const {
    drawPass(window, map, GameMap::ZIndex::LAYER_2, Filter::NoRail);
    drawPass(window, map, GameMap::ZIndex::LAYER_3, Filter::All);
}

void MapView::drawTile(sf::RenderWindow& window, const GameMap::Tile& tile, const int x, const int y) const {
    const sf::IntRect rect(
        tile.texture.col * TEXTURE_TILE_SIZE, tile.texture.row * TEXTURE_TILE_SIZE,
        TEXTURE_TILE_SIZE, TEXTURE_TILE_SIZE
    );

    const auto& [offsetX, offsetY, scale, rotation] = tile.modifier;

    sf::Sprite sprite(m_texture, rect);
    sprite.setRotation(static_cast<float>(rotation));
    sprite.setOrigin(TEXTURE_TILE_SIZE / 2.f, TEXTURE_TILE_SIZE / 2.f);
    sprite.setScale(scale * TEXTURE_SCALE, scale * TEXTURE_SCALE);

    sprite.setPosition(
        static_cast<float>(x * TILE_STEP) + TILE_SIZE / 2.f + offsetX,
        static_cast<float>(y * TILE_STEP) + TILE_SIZE / 2.f + offsetY
    );
    window.draw(sprite);
}

void MapView::drawPass(sf::RenderWindow& window, const Map& map, const int z, const Filter filter) const {
    const sf::View view = window.getView();
    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f half = view.getSize() / 2.f;

    const int minX = std::max(0, static_cast<int>(std::floor((center.x - half.x) / TILE_STEP)) - VISIBLE_MARGIN);
    const int maxX = std::min(map.width - 1, static_cast<int>(std::floor((center.x + half.x) / TILE_STEP)) + VISIBLE_MARGIN);
    const int minY = std::max(0, static_cast<int>(std::floor((center.y - half.y) / TILE_STEP)) - VISIBLE_MARGIN);
    const int maxY = std::min(map.height - 1, static_cast<int>(std::floor((center.y + half.y) / TILE_STEP)) + VISIBLE_MARGIN);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            for (const GameMap::Tile& tile : map.cells[y][x].layers) {
                if (tile.zIndex != z) continue;

                const bool rail = staysUnderPlayer(tile);
                const bool bush = isBush(tile);
                if (filter == Filter::RailOnly && !rail) continue;
                if (filter == Filter::NoRail && rail) continue;
                if (filter == Filter::BushOnly && !bush) continue;
                if (filter == Filter::NoBush && bush) continue;

                drawTile(window, tile, x, y);
            }
        }
    }
}
