#include "models/world/World.h"

#include "utils/Geometry.h"
#include <algorithm>
#include <cmath>
#include <typeinfo>

/** Fights between the player and the bots */

namespace {
    constexpr float MIN_MELEE_ARC = 30.f;

    // The second character does the part of the move that a wall refused to the first one
    void separate(Character& a, Character& b, const Map& map) {
        const sf::Vector2f offset = b.getPosition() - a.getPosition();
        const float distance = length(offset);
        const float minDistance = Character::getRadius() * 2.f;
        if (distance >= minDistance) return;

        const sf::Vector2f normal = distance > 0.001f ? offset / distance : sf::Vector2f(1.f, 0.f);
        const float overlap = minDistance - distance;

        const sf::Vector2f moved = a.pushBy(-normal * (overlap / 2.f), map);
        b.pushBy(normal * (overlap - length(moved)), map);
    }

    bool meleeTouches(const Combat::MeleeHit& hit, const Character& target) {
        const sf::Vector2f toTarget = target.getPosition() - hit.origin;
        const float distance = length(toTarget);
        if (distance > hit.reach + Character::getRadius()) return false;
        if (distance < 1.f) return true;

        const float halfArc = std::max(hit.arc, MIN_MELEE_ARC) / 2.f;
        const sf::Vector2f direction = toTarget / distance;
        return direction.x * hit.direction.x + direction.y * hit.direction.y >= std::cos(halfArc * DEG_TO_RAD);
    }

    bool blastTouches(const Combat::Blast& blast, const Character& target) {
        return length(target.getPosition() - blast.position) < blast.radius + Character::getRadius();
    }

    float areaDamage(const Combat& combat, const Character& target) {
        float damage = 0.f;

        for (const Combat::MeleeHit& hit : combat.meleeHits()) {
            if (meleeTouches(hit, target)) damage += hit.damage;
        }

        for (const Combat::Blast& blast : combat.blasts()) {
            if (blastTouches(blast, target)) damage += blast.damage;
        }

        return damage;
    }

    float ownerDamage(const Combat& combat, const Character& owner) {
        float damage = 0.f;

        for (const Combat::Blast& blast : combat.blasts()) {
            if (blast.hurtsOwner && blastTouches(blast, owner)) damage += blast.damage;
        }

        return damage;
    }
}

std::vector<World::Fighter> World::getFighters() {
    std::vector<Fighter> fighters = {{&m_player, &m_playerCombat}};
    for (Opponent& opponent : m_opponents) {
        fighters.push_back({&opponent.bot, &opponent.combat});
    }
    return fighters;
}

// Closest enemy he can see, or just the closest one if he sees nobody
const Character& World::chooseTarget(const Opponent& self, const std::vector<Fighter>& fighters) const {
    const Character& body = self.bot;
    const Character* closest = nullptr;
    const Character* closestSeen = nullptr;
    float bestDistance = 0.f;
    float bestSeenDistance = 0.f;

    for (const Fighter& other : fighters) {
        if (other.body == &body) continue;

        const float distance = length(other.body->getPosition() - body.getPosition());
        if (closest == nullptr || distance < bestDistance) {
            closest = other.body;
            bestDistance = distance;
        }

        const bool smoke = isSmokeBetween(body.getPosition(), other.body->getPosition(), fighters);
        if (!self.bot.sees(*other.body, m_map, smoke)) continue;

        if (closestSeen == nullptr || distance < bestSeenDistance) {
            closestSeen = other.body;
            bestSeenDistance = distance;
        }
    }

    return closestSeen != nullptr ? *closestSeen : *closest;
}

bool World::isSmokeBetween(const sf::Vector2f from, const sf::Vector2f to, const std::vector<Fighter>& fighters) {
    for (const Fighter& fighter : fighters) {
        if (fighter.combat->smokeBetween(from, to)) return true;
    }
    return false;
}

void World::hurt(const Fighter& victim, const float damage, const Fighter& attacker) {
    if (damage <= 0.f) return;

    const bool wasAlive = victim.body->isAlive();
    victim.body->takeDamage(damage);

    const Character& killer = *attacker.body;
    const bool killedByPlayer = wasAlive && !victim.body->isAlive() && typeid(killer) == typeid(Player);
    if (killedByPlayer) ++m_kills;

    // RTTI finds the real type behind the Character, only a bot can be alerted
    if (Bot* bot = dynamic_cast<Bot*>(victim.body)) bot->alert(attacker.body->getPosition());
}

void World::updateOpponents(const sf::Time dt) {
    const std::vector<Fighter> fighters = getFighters();

    for (Opponent& opponent : m_opponents) {
        Bot& bot = opponent.bot;
        const Character& target = chooseTarget(opponent, fighters);

        bot.setTarget(target, isSmokeBetween(bot.getPosition(), target.getPosition(), fighters));
        bot.update(dt, m_map);
        opponent.combat.update(dt, bot, m_map);
    }
}

void World::resolveFights() {
    const std::vector<Fighter> fighters = getFighters();

    for (const Fighter& owner : fighters) {
        for (const Fighter& other : fighters) {
            if (other.body != owner.body) owner.combat->triggerMines(other.body->getPosition());
        }
    }

    for (const Fighter& victim : fighters) {
        for (const Fighter& attacker : fighters) {
            if (attacker.body == victim.body) continue;

            const float damage = attacker.combat->hitCharacter(victim.body->getPosition(), Character::getRadius());
            hurt(victim, damage, attacker);
        }
    }

    // Must come after the bullets because a rocket that hits someone creates its blast there
    for (const Fighter& victim : fighters) {
        for (const Fighter& attacker : fighters) {
            if (attacker.body == victim.body) continue;
            hurt(victim, areaDamage(*attacker.combat, *victim.body), attacker);
        }
        victim.body->takeDamage(ownerDamage(*victim.combat, *victim.body));
    }

    for (std::size_t i = 0; i < fighters.size(); ++i) {
        for (std::size_t j = i + 1; j < fighters.size(); ++j) {
            separate(*fighters[i].body, *fighters[j].body, m_map);
        }
    }

    const auto isDead = [](const Opponent& opponent) { return !opponent.bot.isAlive(); };
    m_opponents.erase(std::remove_if(m_opponents.begin(), m_opponents.end(), isDead), m_opponents.end());
}

void World::separateGuardians() {
    for (Guardian& guardian : m_guardians) {
        separate(m_player, guardian, m_map);
        for (Opponent& opponent : m_opponents) separate(opponent.bot, guardian, m_map);
    }
}
