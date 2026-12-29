#include "models/map/Tile.h"

bool GameMap::sameTexture(const Texture& a, const Texture& b) {
    return a.col == b.col && a.row == b.row;
}
