#ifndef OGNENNYOSTROV_WARDEN_H
#define OGNENNYOSTROV_WARDEN_H

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>

#include "models/entities/Prisoner.h"
#include "models/map/Tile.h"

// Un gardien : il fait sa ronde sur les chemins de la carte et regarde devant lui.
// Il ne tire pas. S'il voit un prisonnier, il révèle sa position à tout le monde (voir Game).
class Warden {
public:
    static constexpr float VIEW_RANGE = 500.f;   // distance de vue (px)
    static constexpr float VIEW_ANGLE = 80.f;    // largeur du cône de vision (degrés)

    Warden(sf::Vector2i startCell, unsigned int seed);

    void update(sf::Time dt, const Map& map);
    [[nodiscard]] bool sees(const Prisoner& target, const Map& map) const;
    [[nodiscard]] bool looksAt(sf::Vector2f point, float range, const Map& map) const;

    static bool isPathCell(const Map& map, int x, int y);

    Prisoner& getBody() { return body; }
    [[nodiscard]] const Prisoner& getBody() const { return body; }
    [[nodiscard]] sf::Vector2f getFacing() const { return facing; }

private:
    void chooseNextCell(const Map& map);

    Prisoner body{{0.f, 0.f}};
    std::mt19937 rng;

    sf::Vector2i cell;           // case vers laquelle il marche
    sf::Vector2i previousCell;   // case d'où il vient (il évite de faire demi-tour)
    sf::Vector2f facing{0.f, 1.f};
    float time = 0.f;            // sert à balayer le regard de gauche à droite
};

#endif // OGNENNYOSTROV_WARDEN_H
