#include "models/entities/Bot.h"

#include "core/Config.h"
#include "models/map/PathFinding.h"
#include "models/weapons/Weapons.h"
#include "utils/Geometry.h"
#include <cmath>

/** Brain of the bots, all the difficulty settings are at the top */

namespace {
    // Speeds are a part of the player speed
    constexpr float WALK = 0.45f;
    constexpr float RUN = 0.8f;
    constexpr float HUNT = 0.9f;
    constexpr float STRAFE = 0.3f;

    constexpr float VIEW_RANGE = 650.f;
    constexpr float VIEW_COS = 0.5f;        // cone of 120 degrees
    constexpr float FEEL_RANGE = 140.f;     // he notices somebody this close even behind him
    constexpr float WEAK_HEALTH = 30.f;

    // Durations in seconds
    constexpr float REACTION_TIME = 0.5f;
    constexpr float FORGET_TIME = 1.5f;
    constexpr float AIM_TIME = 0.4f;
    constexpr float SHOT_INTERVAL = 0.9f;
    constexpr float STRAFE_TIME = 1.5f;
    constexpr float SEARCH_TIME = 5.f;
    constexpr float HUNT_TIME = 45.f;
    constexpr float FLEE_TIME = 4.f;
    constexpr float AVOID_TIME = 1.5f;
    constexpr float PATROL_TIME = 6.f;
    constexpr float EXPLORE_RETRY_TIME = 5.f;

    constexpr float ARRIVAL_DISTANCE = 10.f;
    constexpr float PATH_POINT_DISTANCE = 24.f;
    constexpr float BODY_CHECK_STEP = 20.f;
    constexpr int PATROL_POINT_TRIES = 20;

    float dot(const sf::Vector2f a, const sf::Vector2f b) {
        return a.x * b.x + a.y * b.y;
    }
}

Bot::Bot(const unsigned int seed, const BotType type) {
    rng.seed(seed);
    this->type = type;
    setWeapon(Weapons::indexOf(&Weapons::PISTOL));
}

void Bot::setTarget(const Character& newTarget, const bool smoke) {
    target = &newTarget;
    targetInSmoke = smoke;
}

void Bot::update(const sf::Time dt, const Map& map) {
    if (target == nullptr) return;
    if (type == BotType::Chaser && state == BotState::Patrol) hunt(target->getPosition(), map);

    const float seconds = dt.asSeconds();
    timeInState += seconds;
    exploreDelay -= seconds;
    trigger = false;

    const bool seen = sees(*target, map, targetInSmoke);
    if (seen) lastSeen = target->getPosition();
    const float distance = length(target->getPosition() - getPosition());

    if (seen && isWeak() && state != BotState::Flee) {
        danger = lastSeen;
        changeState(BotState::Flee);
    }

    switch (state) {
        case BotState::Patrol:
            if (seen) changeState(BotState::Suspicious);
            else patrol(seconds, map);
            break;

        case BotState::Suspicious: suspicious(seen); break;
        case BotState::Chase:      chase(seen, distance); break;
        case BotState::Shoot:      shoot(seconds, seen, distance); break;
        case BotState::Search:     search(seen); break;
        case BotState::Hunt:       followPath(seen, HUNT); break;
        case BotState::Explore:    followPath(seen, WALK); break;
        case BotState::Avoid:      moveAway(RUN, BotState::Patrol, AVOID_TIME); break;
        case BotState::Flee:       moveAway(RUN, BotState::Patrol, FLEE_TIME); break;
    }

    setAimDirection(facing);
    setTrigger(trigger);
    Character::update(dt, map);
}

void Bot::alert(const sf::Vector2f position) {
    lastSeen = position;
    danger = position;

    if (state == BotState::Patrol || state == BotState::Suspicious || state == BotState::Explore) {
        changeState(BotState::Search);
    }
}

void Bot::hunt(const sf::Vector2f position, const Map& map) {
    if (state == BotState::Chase || state == BotState::Shoot || state == BotState::Flee) return;
    if (isWeak()) return;

    path = findPath(map, getPosition(), position);
    nextPoint = 0;
    lastSeen = position;
    changeState(path.empty() ? BotState::Search : BotState::Hunt);
}

void Bot::explore(const sf::Vector2f chest, const Map& map) {
    path = findPath(map, getPosition(), chest);
    nextPoint = 0;

    if (path.empty()) exploreDelay = EXPLORE_RETRY_TIME;
    else changeState(BotState::Explore);
}

void Bot::avoid(const sf::Vector2f guardian) {
    if (state != BotState::Patrol && state != BotState::Explore) return;

    danger = guardian;
    changeState(BotState::Avoid);
}

void Bot::patrol(const float dt, const Map& map) {
    if (pause > 0.f) {
        pause -= dt;
        stop();
        return;
    }

    if (!hasPatrolPoint) {
        hasPatrolPoint = pickPatrolPoint(map);
        patrolTime = 0.f;

        if (!hasPatrolPoint) {
            pause = 0.5f;
            return;
        }
    }

    patrolTime += dt;
    const bool arrived = length(patrolPoint - getPosition()) < ARRIVAL_DISTANCE;
    const bool stuck = patrolTime > PATROL_TIME;

    if (arrived || stuck) {
        hasPatrolPoint = false;
        pause = randomBetween(0.5f, 2.f);
        stop();
        return;
    }

    moveTowards(patrolPoint, WALK);
}

void Bot::suspicious(const bool sees) {
    stop();
    lookAt(lastSeen);

    if (sees && timeInState > REACTION_TIME) changeState(BotState::Chase);
    else if (!sees && timeInState > FORGET_TIME) changeState(BotState::Patrol);
}

void Bot::chase(const bool sees, const float distance) {
    moveTowards(lastSeen, RUN);

    if (sees && distance < shootRange()) changeState(BotState::Shoot);
    else if (!sees) changeState(BotState::Search);
}

void Bot::shoot(const float dt, const bool sees, const float distance) {
    lookAt(lastSeen);

    // Moving sideways makes him harder to hit and gets him out of wall corners
    const bool left = static_cast<int>(timeInState / STRAFE_TIME) % 2 == 0;
    const sf::Vector2f side(-facing.y, facing.x);
    setDirection(side * (left ? STRAFE : -STRAFE));

    if (!sees || distance > shootRange() * 1.2f) {
        changeState(BotState::Chase);
        return;
    }

    shotTimer -= dt;
    if (timeInState > AIM_TIME && shotTimer <= 0.f) {
        trigger = true;
        shotTimer = SHOT_INTERVAL;
    }
}

void Bot::search(const bool sees) {
    if (sees) {
        changeState(BotState::Chase);
        return;
    }

    moveTowards(lastSeen, WALK);

    if (timeInState > SEARCH_TIME) changeState(BotState::Patrol);
}

void Bot::followPath(const bool sees, const float speed) {
    if (sees) {
        changeState(BotState::Suspicious);
        return;
    }

    const bool arrived = nextPoint >= path.size();
    if (arrived || timeInState > HUNT_TIME) {
        changeState(state == BotState::Hunt ? BotState::Search : BotState::Patrol);
        return;
    }

    moveTowards(path[nextPoint], speed);
    if (length(path[nextPoint] - getPosition()) < PATH_POINT_DISTANCE) ++nextPoint;
}

void Bot::moveAway(const float speed, const BotState after, const float duration) {
    const sf::Vector2f away = getPosition() - danger;
    const float distance = length(away);
    const sf::Vector2f direction = distance > 0.001f ? away / distance : facing;

    moveTowards(getPosition() + direction * 100.f, speed);
    if (timeInState > duration) changeState(after);
}

void Bot::moveTowards(const sf::Vector2f point, const float speedFactor) {
    if (length(point - getPosition()) < ARRIVAL_DISTANCE) {
        stop();
        return;
    }

    lookAt(point);
    setDirection(facing * speedFactor);
}

void Bot::lookAt(const sf::Vector2f point) {
    const sf::Vector2f toPoint = point - getPosition();
    const float distance = length(toPoint);
    if (distance > 0.001f) facing = toPoint / distance;
}

void Bot::stop() {
    setDirection({0.f, 0.f});
}

bool Bot::isWeak() const {
    return getHealth() < WEAK_HEALTH || getWeaponType() == nullptr;
}

float Bot::shootRange() const {
    const Weapons::Weapon* weapon = getWeaponType();
    if (weapon == nullptr) return 0.f;

    // Melee range starts at the edge of the body and distances are between the centers
    if (weapon->kind == Weapons::WeaponKind::Melee) return weapon->range + 2.f * Character::getRadius();

    // Keeps a margin so the bullets really reach the target
    return weapon->range * 0.9f;
}

bool Bot::sees(const Character& target, const Map& map, const bool smoke) const {
    const sf::Vector2f toTarget = target.getPosition() - getPosition();
    const float distance = length(toTarget);

    if (distance < 1.f) return true;
    if (distance > VIEW_RANGE) return false;

    if (distance > FEEL_RANGE) {
        if (dot(facing, toTarget / distance) < VIEW_COS) return false;
        if (target.isHidden(map)) return false;
        if (smoke) return false;
    }

    // A shorter ray means that a wall is in between
    return Character::castRay(getPosition(), toTarget / distance, distance, map) >= distance;
}

// Random point close to him that he can reach in a straight line
bool Bot::pickPatrolPoint(const Map& map) {
    const sf::Vector2f start = getPosition();

    for (int attempt = 0; attempt < PATROL_POINT_TRIES; ++attempt) {
        const float angle = randomBetween(0.f, 6.2832f);
        const float distance = randomBetween(2.f, 6.f) * TILE_STEP;
        const sf::Vector2f point = start + sf::Vector2f(std::cos(angle), std::sin(angle)) * distance;

        bool free = true;
        const int steps = static_cast<int>(distance / BODY_CHECK_STEP);
        for (int i = 1; i <= steps && free; ++i) {
            free = Character::canStandAt(start + (point - start) * (static_cast<float>(i) / steps), map);
        }

        if (free) {
            patrolPoint = point;
            return true;
        }
    }
    return false;
}

float Bot::randomBetween(const float min, const float max) {
    return std::uniform_real_distribution(min, max)(rng);
}

void Bot::changeState(const BotState newState) {
    state = newState;
    timeInState = 0.f;
    hasPatrolPoint = false;
}
