#ifndef OGNENNYOSTROV_WORLD_H
#define OGNENNYOSTROV_WORLD_H

#include "core/Config.h"
#include "models/entities/Bot.h"
#include "models/entities/Guardian.h"
#include "models/entities/Player.h"
#include "models/map/Tile.h"
#include "models/weapons/Combat.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <vector>

/** State and rules of one game, without any drawing or input */

struct Opponent {
    int id = 0;   // stays the same when other opponents die
    Bot bot;
    Combat combat;
};

class World {
public:
    void start(int seed);

    // One frame calls these steps in this order
    void updatePlayer(sf::Time dt);
    void updateOpponents(sf::Time dt);
    void resolveFights();
    void updateGuardians(sf::Time dt);
    void separateGuardians();
    void updateBotGoals();

    // Opens the closest chest, or toggles the closest door if there is no chest
    void interact();
    sf::Vector2f getCameraShake();

    [[nodiscard]] bool isWon() const { return opponents.empty(); }
    [[nodiscard]] bool isLost() const { return !player.isAlive(); }

    [[nodiscard]] Player& getPlayer() { return player; }
    [[nodiscard]] const Player& getPlayer() const { return player; }
    [[nodiscard]] const Combat& getPlayerCombat() const { return playerCombat; }
    [[nodiscard]] const std::vector<Opponent>& getOpponents() const { return opponents; }
    [[nodiscard]] const std::vector<Guardian>& getGuardians() const { return guardians; }
    [[nodiscard]] const Map& getMap() const { return map; }
    [[nodiscard]] int getKills() const { return kills; }
    [[nodiscard]] float getTimeBeforeReveal() const { return periodicRevealTimer; }

private:
    struct Fighter {
        Character* body;
        Combat* combat;
        Opponent* opponent;   // nullptr for the player
    };

    void spawnOpponents(int seed);
    void spawnGuardians(int seed);

    void spotPrisoners(const Guardian& guardian);
    void revealEverybody();
    void sendOpponentsToRevealed();

    std::vector<Fighter> getFighters();
    [[nodiscard]] const Character& chooseTarget(const Opponent& self, const std::vector<Fighter>& fighters) const;
    [[nodiscard]] static bool isSmokeBetween(sf::Vector2f from, sf::Vector2f to, const std::vector<Fighter>& fighters);
    void hurt(const Fighter& victim, float damage, const Fighter& attacker);

    bool openChestNear(Character& character);
    void toggleNearestDoor();
    bool hasRoomForEverybody();

    Map map;
    Player player;
    Combat playerCombat;
    std::vector<Opponent> opponents;
    std::vector<Guardian> guardians;

    int kills = 0;
    float periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;
};

#endif // OGNENNYOSTROV_WORLD_H
