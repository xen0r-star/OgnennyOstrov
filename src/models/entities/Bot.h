#ifndef OGNENNYOSTROV_BOT_H
#define OGNENNYOSTROV_BOT_H

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>

#include "models/entities/Prisoner.h"
#include "models/map/Tile.h"

enum class BotState { Patrol, Suspicious, Chase, Shoot, Search };

// Un bot = un prisonnier (le corps) + un cerveau qui remplace le clavier et la souris
class Bot {
public:
    explicit Bot(unsigned int seed);

    // smoke : un nuage de fumée se trouve entre lui et la cible
    void update(sf::Time dt, const Prisoner& target, const Map& map, bool smoke);
    void alert(sf::Vector2f position);   // il a été touché : il va voir d'où ça vient

    Prisoner& getBody() { return body; }
    [[nodiscard]] const Prisoner& getBody() const { return body; }

private:
    // Une fonction par état
    void patrol(float dt, const Map& map);
    void suspicious(bool sees);
    void chase(bool sees, float distance);
    void shoot(float dt, bool sees, float distance);
    void search(bool sees);

    // Outils
    void moveTowards(sf::Vector2f point, float speedFactor);
    void lookAt(sf::Vector2f point);
    void stop();
    [[nodiscard]] bool sees(const Prisoner& target, const Map& map, bool smoke) const;
    [[nodiscard]] float shootRange() const;
    bool pickPatrolPoint(const Map& map);
    float randomBetween(float min, float max);
    void changeState(BotState newState);

    Prisoner body{{0.f, 0.f}};
    std::mt19937 rng;

    // Cerveau
    BotState state = BotState::Patrol;
    float timeInState = 0.f;
    sf::Vector2f facing{0.f, 1.f};   // où il regarde (longueur 1)
    sf::Vector2f lastSeen;           // mémoire : dernier endroit où il t'a vu
    bool trigger = false;            // appuie sur la gâchette cette frame ?

    // Patrouille
    sf::Vector2f patrolPoint;
    bool hasPatrolPoint = false;
    float patrolTime = 0.f;          // depuis combien de temps il marche vers ce point
    float pause = 0.f;               // pause entre deux points

    // Tir
    float shotTimer = 0.f;           // temps avant le prochain tir
};

#endif // OGNENNYOSTROV_BOT_H
