#include "models/world/World.h"

#include "models/map/MapGenerator.h"
#include "utils/Geometry.h"
#include <algorithm>
#include <iostream>
#include <random>

/** Start of a game, guardians, reveal rules and goals of the bots */

namespace {
    constexpr int MAP_SIZE = 65;
    constexpr int OPPONENT_COUNT = 3;
    constexpr int BOT_TYPE_COUNT = 3;
    constexpr int GUARDIAN_COUNT = 5;
    constexpr float GUARDIAN_MIN_DISTANCE = 10.f * TILE_STEP;

    // Bots move away a bit before a guardian can really see them
    constexpr float AVOID_MARGIN = 200.f;
}

World::World()
    : m_kills(0),
      m_periodicRevealTimer(PERIODIC_REVEAL_INTERVAL) {}

void World::start(const int seed) {
    m_playerCombat.clear();
    m_kills = 0;
    m_periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;

    m_map = MapGenerator::generateMap(MAP_SIZE, MAP_SIZE, seed);

    m_player = Player();
    const GameMap::SpawnPoint& spawn = m_map.spawns[0];
    if (!m_player.moveToNearestFreeSpot(tileCenter(spawn.x, spawn.y), m_map)) {
        std::cerr << "No free spot found to spawn the prisoner" << std::endl;
    }

    spawnOpponents(seed);
    spawnGuardians(seed);
}

void World::spawnOpponents(const int seed) {
    m_opponents.clear();

    for (int i = 0; i < OPPONENT_COUNT; ++i) {
        const unsigned int botSeed = static_cast<unsigned int>(seed) + i + 1;
        Opponent opponent{i, Bot(botSeed, static_cast<BotType>(i % BOT_TYPE_COUNT)), Combat()};

        // The player already uses the first spawn point
        const GameMap::SpawnPoint& spawn = m_map.spawns[(i + 1) % m_map.spawns.size()];
        opponent.bot.moveToNearestFreeSpot(tileCenter(spawn.x, spawn.y), m_map);

        m_opponents.push_back(opponent);
    }
}

void World::spawnGuardians(const int seed) {
    m_guardians.clear();
    std::mt19937 rng(static_cast<unsigned int>(seed) * 7u);

    std::vector<sf::Vector2i> pathCells;
    for (int y = 0; y < m_map.height; ++y) {
        for (int x = 0; x < m_map.width; ++x) {
            const sf::Vector2f center = tileCenter(x, y);
            const bool farFromPlayer = length(center - m_player.getPosition()) > GUARDIAN_MIN_DISTANCE;

            if (Guardian::isPathCell(m_map, x, y) && farFromPlayer && Character::canStandAt(center, m_map)) {
                pathCells.push_back({x, y});
            }
        }
    }
    if (pathCells.empty()) return;

    std::shuffle(pathCells.begin(), pathCells.end(), rng);
    for (int i = 0; i < GUARDIAN_COUNT && i < static_cast<int>(pathCells.size()); ++i) {
        m_guardians.push_back(Guardian(pathCells[i], rng()));
    }
}

void World::updatePlayer(const sf::Time dt) {
    m_player.update(dt, m_map);
    m_playerCombat.update(dt, m_player, m_map);
}

sf::Vector2f World::getCameraShake() {
    return m_playerCombat.shakeOffset();
}

void World::updateGuardians(const sf::Time dt) {
    for (Guardian& guardian : m_guardians) {
        guardian.update(dt, m_map);
        spotPrisoners(guardian);
    }

    m_periodicRevealTimer -= dt.asSeconds();
    if (m_periodicRevealTimer <= 0.f) {
        m_periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;
        revealEverybody();
    }

    sendOpponentsToRevealed();
}

void World::spotPrisoners(const Guardian& guardian) {
    if (m_player.canBeSpotted() && guardian.detectPrisoner(m_player, m_map)) m_player.spot();

    for (Opponent& opponent : m_opponents) {
        if (opponent.bot.canBeSpotted() && guardian.detectPrisoner(opponent.bot, m_map)) opponent.bot.spot();
    }
}

void World::revealEverybody() {
    m_player.reveal();
    for (Opponent& opponent : m_opponents) opponent.bot.reveal();
}

// Each bot runs to the closest prisoner who was just revealed
void World::sendOpponentsToRevealed() {
    const std::vector<Fighter> fighters = getFighters();

    for (Opponent& hunter : m_opponents) {
        const Character& body = hunter.bot;
        const Character* closest = nullptr;
        float bestDistance = 0.f;

        for (const Fighter& other : fighters) {
            if (other.body == &body || !other.body->justRevealed()) continue;

            const float distance = length(other.body->getPosition() - body.getPosition());
            if (closest == nullptr || distance < bestDistance) {
                closest = other.body;
                bestDistance = distance;
            }
        }

        if (closest != nullptr) hunter.bot.hunt(closest->getPosition(), m_map);
    }
}

void World::updateBotGoals() {
    for (Opponent& opponent : m_opponents) {
        Bot& bot = opponent.bot;

        for (const Guardian& guardian : m_guardians) {
            if (guardian.looksAt(bot.getPosition(), Guardian::VIEW_RANGE + AVOID_MARGIN, m_map)) {
                bot.avoid(guardian.getPosition());
            }
        }

        if (bot.isIdle()) {
            const GameMap::Chest* closest = nullptr;
            float bestDistance = 0.f;

            for (const GameMap::Chest& chest : m_map.chests) {
                if (chest.opened) continue;

                const float distance = length(tileCenter(chest.x, chest.y) - bot.getPosition());
                if (closest == nullptr || distance < bestDistance) {
                    closest = &chest;
                    bestDistance = distance;
                }
            }

            if (closest != nullptr) bot.explore(tileCenter(closest->x, closest->y), m_map);
        }

        openChestNear(bot);
    }
}
