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

void World::start(const int seed) {
    playerCombat.clear();
    kills = 0;
    periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;

    map = MapGenerator::generateMap(MAP_SIZE, MAP_SIZE, seed);

    player = Player();
    const GameMap::SpawnPoint& spawn = map.spawns[0];
    if (!player.moveToNearestFreeSpot(tileCenter(spawn.x, spawn.y), map)) {
        std::cerr << "No free spot found to spawn the prisoner" << std::endl;
    }

    spawnOpponents(seed);
    spawnGuardians(seed);
}

void World::spawnOpponents(const int seed) {
    opponents.clear();

    for (int i = 0; i < OPPONENT_COUNT; ++i) {
        const unsigned int botSeed = static_cast<unsigned int>(seed) + i + 1;
        Opponent opponent{i, Bot(botSeed, static_cast<BotType>(i % BOT_TYPE_COUNT)), Combat()};

        // The player already uses the first spawn point
        const GameMap::SpawnPoint& spawn = map.spawns[(i + 1) % map.spawns.size()];
        opponent.bot.moveToNearestFreeSpot(tileCenter(spawn.x, spawn.y), map);

        opponents.push_back(opponent);
    }
}

void World::spawnGuardians(const int seed) {
    guardians.clear();
    std::mt19937 rng(static_cast<unsigned int>(seed) * 7u);

    std::vector<sf::Vector2i> pathCells;
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            const sf::Vector2f center = tileCenter(x, y);
            const bool farFromPlayer = length(center - player.getPosition()) > GUARDIAN_MIN_DISTANCE;

            if (Guardian::isPathCell(map, x, y) && farFromPlayer && Character::canStandAt(center, map)) {
                pathCells.push_back({x, y});
            }
        }
    }
    if (pathCells.empty()) return;

    std::shuffle(pathCells.begin(), pathCells.end(), rng);
    for (int i = 0; i < GUARDIAN_COUNT && i < static_cast<int>(pathCells.size()); ++i) {
        guardians.push_back(Guardian(pathCells[i], rng()));
    }
}

void World::updatePlayer(const sf::Time dt) {
    player.update(dt, map);
    playerCombat.update(dt, player, map);
}

sf::Vector2f World::getCameraShake() {
    return playerCombat.shakeOffset();
}

void World::updateGuardians(const sf::Time dt) {
    for (Guardian& guardian : guardians) {
        guardian.update(dt, map);
        spotPrisoners(guardian);
    }

    periodicRevealTimer -= dt.asSeconds();
    if (periodicRevealTimer <= 0.f) {
        periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;
        revealEverybody();
    }

    sendOpponentsToRevealed();
}

void World::spotPrisoners(const Guardian& guardian) {
    if (player.canBeSpotted() && guardian.detectPrisoner(player, map)) player.spot();

    for (Opponent& opponent : opponents) {
        if (opponent.bot.canBeSpotted() && guardian.detectPrisoner(opponent.bot, map)) opponent.bot.spot();
    }
}

void World::revealEverybody() {
    player.reveal();
    for (Opponent& opponent : opponents) opponent.bot.reveal();
}

// Each bot runs to the closest prisoner who was just revealed
void World::sendOpponentsToRevealed() {
    const std::vector<Fighter> fighters = getFighters();

    for (Opponent& hunter : opponents) {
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

        if (closest != nullptr) hunter.bot.hunt(closest->getPosition(), map);
    }
}

void World::updateBotGoals() {
    for (Opponent& opponent : opponents) {
        Bot& bot = opponent.bot;

        for (const Guardian& guardian : guardians) {
            if (guardian.looksAt(bot.getPosition(), Guardian::VIEW_RANGE + AVOID_MARGIN, map)) {
                bot.avoid(guardian.getPosition());
            }
        }

        if (bot.isIdle()) {
            const GameMap::Chest* closest = nullptr;
            float bestDistance = 0.f;

            for (const GameMap::Chest& chest : map.chests) {
                if (chest.opened) continue;

                const float distance = length(tileCenter(chest.x, chest.y) - bot.getPosition());
                if (closest == nullptr || distance < bestDistance) {
                    closest = &chest;
                    bestDistance = distance;
                }
            }

            if (closest != nullptr) bot.explore(tileCenter(closest->x, closest->y), map);
        }

        openChestNear(bot);
    }
}
