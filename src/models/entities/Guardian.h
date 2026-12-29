#ifndef OGNENNYOSTROV_GUARDIAN_H
#define OGNENNYOSTROV_GUARDIAN_H

#include "models/entities/Character.h"
#include "models/map/Tile.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>

/** Prison guard who walks on the paths and reveals the prisoners he sees, he never shoots */

class Guardian : public Character {
public:
    static constexpr float VIEW_RANGE = 500.f;
    static constexpr float VIEW_ANGLE = 80.f;   // degrees

    Guardian(sf::Vector2i startCell, unsigned int seed);

    void update(sf::Time dt, const Map& map) override;

    [[nodiscard]] bool detectPrisoner(const Character& target, const Map& map) const;
    [[nodiscard]] bool looksAt(sf::Vector2f point, float range, const Map& map) const;
    [[nodiscard]] sf::Vector2f getFacing() const { return facing; }

    static bool isPathCell(const Map& map, int x, int y);

private:
    void chooseNextCell(const Map& map);

    std::mt19937 rng;
    sf::Vector2i cell;
    sf::Vector2i previousCell;
    sf::Vector2f facing{0.f, 1.f};
    float time = 0.f;
};

#endif // OGNENNYOSTROV_GUARDIAN_H
