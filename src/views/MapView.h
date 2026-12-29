#ifndef OGNENNYOSTROV_MAPVIEW_H
#define OGNENNYOSTROV_MAPVIEW_H

#include "models/map/Tile.h"
#include <SFML/Graphics.hpp>

/** Draws the tiles around the camera, below or above the characters */

class MapView {
public:
    MapView();

    void drawGround(sf::RenderWindow& window, const Map& map) const;
    void drawOverlay(sf::RenderWindow& window, const Map& map) const;

private:
    enum class Filter { All, RailOnly, NoRail, BushOnly, NoBush };

    sf::Texture m_texture;

    void drawPass(sf::RenderWindow& window, const Map& map, int z, Filter filter) const;
    void drawTile(sf::RenderWindow& window, const GameMap::Tile& tile, int x, int y) const;
};

#endif // OGNENNYOSTROV_MAPVIEW_H
