#ifndef OGNENNYOSTROV_BOT_H
#define OGNENNYOSTROV_BOT_H

#include "models/entities/Character.h"
#include "models/map/Tile.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>
#include <vector>

/** Prisoner played by the computer, a small state machine replaces the keyboard and the mouse */

enum class BotState { Patrol, Suspicious, Chase, Shoot, Search, Hunt, Explore, Avoid, Flee };

enum class BotType { Patrol, Chaser, Random };

class Bot : public Character {
public:
    explicit Bot(unsigned int seed, BotType type = BotType::Patrol);

    void update(sf::Time dt, const Map& map) override;

    void setTarget(const Character& newTarget, bool smoke);
    void alert(sf::Vector2f position);
    void hunt(sf::Vector2f position, const Map& map);
    void explore(sf::Vector2f chest, const Map& map);
    void avoid(sf::Vector2f guardian);

    [[nodiscard]] bool isIdle() const { return state == BotState::Patrol && exploreDelay <= 0.f; }
    [[nodiscard]] bool sees(const Character& target, const Map& map, bool smoke) const;

private:
    void patrol(float dt, const Map& map);
    void suspicious(bool sees);
    void chase(bool sees, float distance);
    void shoot(float dt, bool sees, float distance);
    void search(bool sees);
    void followPath(bool sees, float speed);
    void moveAway(float speed, BotState after, float duration);

    void moveTowards(sf::Vector2f point, float speedFactor);
    void lookAt(sf::Vector2f point);
    void stop();
    void changeState(BotState newState);
    bool pickPatrolPoint(const Map& map);
    float randomBetween(float min, float max);
    [[nodiscard]] float shootRange() const;
    [[nodiscard]] bool isWeak() const;

    BotType type = BotType::Patrol;
    std::mt19937 rng;

    const Character* target = nullptr;
    bool targetInSmoke = false;

    BotState state = BotState::Patrol;
    float timeInState = 0.f;
    sf::Vector2f facing{0.f, 1.f};
    sf::Vector2f lastSeen;
    sf::Vector2f danger;
    bool trigger = false;
    float shotTimer = 0.f;

    sf::Vector2f patrolPoint;
    bool hasPatrolPoint = false;
    float patrolTime = 0.f;
    float pause = 0.f;

    std::vector<sf::Vector2f> path;
    std::size_t nextPoint = 0;
    float exploreDelay = 0.f;   // time to wait after a chest he could not reach
};

#endif // OGNENNYOSTROV_BOT_H
