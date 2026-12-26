#ifndef OGNENNYOSTROV_BOT_H
#define OGNENNYOSTROV_BOT_H

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>
#include <vector>

#include "models/entities/Character.h"
#include "models/map/Tile.h"

// Les humeurs du bot (voir Bot.cpp) :
// Explore = va vers une caisse, Hunt = court vers un ennemi révélé, Avoid = s'écarte d'un gardien, Flee = fuit (peu de PV)
enum class BotState { Patrol, Suspicious, Chase, Shoot, Search, Hunt, Explore, Avoid, Flee };

// Un bot = un prisonnier (le corps) + un cerveau qui remplace le clavier et la souris
enum class BotType { Patrol, Chaser, Random };

class Bot : public Character {
public:
    explicit Bot(unsigned int seed, BotType type = BotType::Patrol);

    // smoke : un nuage de fumée se trouve entre lui et la cible
    void setTarget(const Character& newTarget, bool smoke) { target = &newTarget; targetInSmoke = smoke; }
    void update(sf::Time dt, const Map& map) override;
    void alert(sf::Vector2f position);   // il a été touché : il va voir d'où ça vient
    void hunt(sf::Vector2f position, const Map& map);   // un gardien a révélé quelqu'un là : il y court
    void explore(sf::Vector2f chest, const Map& map);   // il va ouvrir cette caisse
    void avoid(sf::Vector2f warden);                    // un gardien regarde vers lui : il s'écarte

    [[nodiscard]] bool isIdle() const { return state == BotState::Patrol && exploreDelay <= 0.f; }   // libre de partir explorer
    [[nodiscard]] bool sees(const Character& target, const Map& map, bool smoke) const;

private:
    // Une fonction par état
    void patrol(float dt, const Map& map);
    void suspicious(bool sees);
    void chase(bool sees, float distance);
    void shoot(float dt, bool sees, float distance);
    void search(bool sees);
    void followPath(bool sees, float speed);
    void moveAway(float speed, BotState after, float duration);

    // Outils
    void moveTowards(sf::Vector2f point, float speedFactor);
    void lookAt(sf::Vector2f point);
    void stop();
    [[nodiscard]] float shootRange() const;
    [[nodiscard]] bool isWeak() const;
    bool pickPatrolPoint(const Map& map);
    float randomBetween(float min, float max);
    void changeState(BotState newState);

    BotType type;
    const Character* target = nullptr;
    bool targetInSmoke = false;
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

    // Chasse : les points à suivre jusqu'à la position révélée
    std::vector<sf::Vector2f> path;
    std::size_t nextPoint = 0;

    // Éviter / fuir : le point dont il s'éloigne (un gardien, un ennemi)
    sf::Vector2f danger;

    // Explorer : s'il n'a pas trouvé de chemin vers une caisse, il attend un peu avant de réessayer
    float exploreDelay = 0.f;

    // Tir
    float shotTimer = 0.f;           // temps avant le prochain tir
};

#endif // OGNENNYOSTROV_BOT_H
