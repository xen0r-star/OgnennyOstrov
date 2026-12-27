#ifndef CONFIG_H
#define CONFIG_H

constexpr auto WINDOW_TITLE = "Ognenny Ostrov";

constexpr int TILE_SIZE = 128;                 // Px
constexpr int TILE_STEP = TILE_SIZE - 8;

constexpr float CAMERA_VISIBLE_HEIGHT = 900.f; // Camera zoom (Px)
constexpr float CAMERA_SMOOTHNESS = 8.f;       // Camera smoothness (higher = smoother)

constexpr float PLAYER_DRAW_SIZE = 84.f;       // Px

// Position reveal (game rules)
constexpr float REVEAL_DURATION = 3.f;            // a revealed position stays visible to everyone for 3 s (s)
constexpr float SPOT_COOLDOWN = 10.f;             // after being spotted by a warden, nobody can spot you again for 10 s (s)
constexpr float PERIODIC_REVEAL_INTERVAL = 60.f;  // every minute, everybody's position is revealed (s)

#endif // CONFIG_H
