#ifndef OGNENNYOSTROV_GEOMETRY_H
#define OGNENNYOSTROV_GEOMETRY_H

#include <SFML/System/Vector2.hpp>

/** Small math helpers shared by the whole game */

inline constexpr float PI = 3.14159265f;
inline constexpr float RAD_TO_DEG = 180.f / PI;
inline constexpr float DEG_TO_RAD = PI / 180.f;

float length(sf::Vector2f vector);

// World position in pixels of the center of a map tile
sf::Vector2f tileCenter(int x, int y);

#endif // OGNENNYOSTROV_GEOMETRY_H
