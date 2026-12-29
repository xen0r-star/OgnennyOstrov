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
    World();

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

    [[nodiscard]] bool isWon() const { return m_opponents.empty(); }
    [[nodiscard]] bool isLost() const { return !m_player.isAlive(); }

    [[nodiscard]] Player& getPlayer() { return m_player; }
    [[nodiscard]] const Player& getPlayer() const { return m_player; }
    [[nodiscard]] const Combat& getPlayerCombat() const { return m_playerCombat; }
    [[nodiscard]] const std::vector<Opponent>& getOpponents() const { return m_opponents; }
    [[nodiscard]] const std::vector<Guardian>& getGuardians() const { return m_guardians; }
    [[nodiscard]] const Map& getMap() const { return m_map; }
    [[nodiscard]] int getKills() const { return m_kills; }
    [[nodiscard]] float getTimeBeforeReveal() const { return m_periodicRevealTimer; }

private:
    struct Fighter {
        Character* body;
        Combat* combat;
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

    Map m_map;
    Player m_player;
    Combat m_playerCombat;
    std::vector<Opponent> m_opponents;
    std::vector<Guardian> m_guardians;

    int m_kills;
    float m_periodicRevealTimer;
};

#endif // OGNENNYOSTROV_WORLD_H
