#ifndef OGNENNYOSTROV_WEAPONATLAS_H
#define OGNENNYOSTROV_WEAPONATLAS_H

#include "core/Config.h"
#include "models/weapons/Weapons.h"

/** Size of the weapons in weapons.png and how a character holds them */

// The origin is the center of a player who looks up, one unit is one pixel of the atlas
namespace WeaponAtlas {
    inline constexpr int COLUMNS = 7;
    inline constexpr int ROWS = 4;
    inline constexpr int CELL = 128;
    inline constexpr int WIDTH = COLUMNS * CELL;
    inline constexpr int HEIGHT = ROWS * CELL;

    inline constexpr float PLAYER_FRAME = 45.f;
    inline constexpr float HAND_DIAMETER = 18.f;
    inline constexpr float UNIT = PLAYER_DRAW_SIZE / PLAYER_FRAME;   // game pixels per atlas unit

    inline constexpr float WALL_TOLERANCE = 10.f;   // a weapon can go a bit inside the wall
    inline constexpr float RAISED_GRIP = 3.f;
    inline constexpr float RAISED_SCALE = 0.2f;
    inline constexpr float BLOCK_RAISE = 0.5f;      // above this level the weapon cannot attack

    struct Point {
        float x;
        float y;
    };

    struct Sprite {
        const Weapons::Weapon* weapon;
        int col;
        int row;
        int hands;
        float length;
        Point offset;   // center of the cell
        Point handRight;
        Point handLeft;
    };

    // A raised weapon is squeezed towards the main hand
    struct Pose {
        float scale;
        float gripFrom;
        float gripTo;

        [[nodiscard]] Point apply(Point point) const;
    };

    // Same index as in the list of all weapons, nullptr for bare hands
    const Sprite* find(int weapon);

    // Distance from the center of the player to the front of the weapon
    float reach(const Sprite& sprite);

    // How much to raise the weapon in front of a wall, from 0 to 1
    float raiseNeeded(float reachForward, float gripForward, float wallDistance);
    float raiseNeeded(const Sprite& sprite, float wallDistance);

    bool isBlocked(const Sprite& sprite, float wallDistance);
    Pose poseFor(float gripForward, float raise);
}

#endif // OGNENNYOSTROV_WEAPONATLAS_H
