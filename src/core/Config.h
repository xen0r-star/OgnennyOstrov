#ifndef OGNENNYOSTROV_CONFIG_H
#define OGNENNYOSTROV_CONFIG_H

/** Constants shared by the whole game, sizes are in pixels and times in seconds */

constexpr auto WINDOW_TITLE = "Ognenny Ostrov";

// The step is smaller than the size so the tiles overlap a bit
constexpr int TILE_SIZE = 128;
constexpr int TILE_STEP = TILE_SIZE - 8;

constexpr float CAMERA_VISIBLE_HEIGHT = 900.f;
constexpr float CAMERA_SMOOTHNESS = 8.f;   // a higher value follows the player faster

constexpr float PLAYER_DRAW_SIZE = 84.f;

constexpr float REVEAL_DURATION = 3.f;
constexpr float SPOT_COOLDOWN = 10.f;
constexpr float PERIODIC_REVEAL_INTERVAL = 60.f;

#endif // OGNENNYOSTROV_CONFIG_H
