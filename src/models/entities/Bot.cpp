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

Bot::Bot(const unsigned int seed, const BotType type)
    : m_type(type),
      m_rng(seed),
      m_target(nullptr),
      m_targetInSmoke(false),
      m_state(BotState::Patrol),
      m_timeInState(0.f),
      m_facing(0.f, 1.f),
      m_trigger(false),
      m_shotTimer(0.f),
      m_hasPatrolPoint(false),
      m_patrolTime(0.f),
      m_pause(0.f),
      m_nextPoint(0),
      m_exploreDelay(0.f) {
    setWeapon(Weapons::indexOf(&Weapons::PISTOL));
}

void Bot::setTarget(const Character& newTarget, const bool smoke) {
    m_target = &newTarget;
    m_targetInSmoke = smoke;
}

void Bot::update(const sf::Time dt, const Map& map) {
    if (m_target == nullptr) return;
    if (m_type == BotType::Chaser && m_state == BotState::Patrol) hunt(m_target->getPosition(), map);

    const float seconds = dt.asSeconds();
    m_timeInState += seconds;
    m_exploreDelay -= seconds;
    m_trigger = false;

    const bool seen = sees(*m_target, map, m_targetInSmoke);
    if (seen) m_lastSeen = m_target->getPosition();
    const float distance = length(m_target->getPosition() - getPosition());

    if (seen && isWeak() && m_state != BotState::Flee) {
        m_danger = m_lastSeen;
        changeState(BotState::Flee);
    }

    switch (m_state) {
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

    setAimDirection(m_facing);
    setTrigger(m_trigger);
    Character::update(dt, map);
}

void Bot::alert(const sf::Vector2f position) {
    m_lastSeen = position;
    m_danger = position;

    if (m_state == BotState::Patrol || m_state == BotState::Suspicious || m_state == BotState::Explore) {
        changeState(BotState::Search);
    }
}

void Bot::hunt(const sf::Vector2f position, const Map& map) {
    if (m_state == BotState::Chase || m_state == BotState::Shoot || m_state == BotState::Flee) return;
    if (isWeak()) return;

    m_path = findPath(map, getPosition(), position);
    m_nextPoint = 0;
    m_lastSeen = position;
    changeState(m_path.empty() ? BotState::Search : BotState::Hunt);
}

void Bot::explore(const sf::Vector2f chest, const Map& map) {
    m_path = findPath(map, getPosition(), chest);
    m_nextPoint = 0;

    if (m_path.empty()) m_exploreDelay = EXPLORE_RETRY_TIME;
    else changeState(BotState::Explore);
}

void Bot::avoid(const sf::Vector2f guardian) {
    if (m_state != BotState::Patrol && m_state != BotState::Explore) return;

    m_danger = guardian;
    changeState(BotState::Avoid);
}

void Bot::patrol(const float dt, const Map& map) {
    if (m_pause > 0.f) {
        m_pause -= dt;
        stop();
        return;
    }

    if (!m_hasPatrolPoint) {
        m_hasPatrolPoint = pickPatrolPoint(map);
        m_patrolTime = 0.f;

        if (!m_hasPatrolPoint) {
            m_pause = 0.5f;
            return;
        }
    }

    m_patrolTime += dt;
    const bool arrived = length(m_patrolPoint - getPosition()) < ARRIVAL_DISTANCE;
    const bool stuck = m_patrolTime > PATROL_TIME;

    if (arrived || stuck) {
        m_hasPatrolPoint = false;
        m_pause = randomBetween(0.5f, 2.f);
        stop();
        return;
    }

    moveTowards(m_patrolPoint, WALK);
}

void Bot::suspicious(const bool sees) {
    stop();
    lookAt(m_lastSeen);

    if (sees && m_timeInState > REACTION_TIME) changeState(BotState::Chase);
    else if (!sees && m_timeInState > FORGET_TIME) changeState(BotState::Patrol);
}

void Bot::chase(const bool sees, const float distance) {
    moveTowards(m_lastSeen, RUN);

    if (sees && distance < shootRange()) changeState(BotState::Shoot);
    else if (!sees) changeState(BotState::Search);
}

void Bot::shoot(const float dt, const bool sees, const float distance) {
    lookAt(m_lastSeen);

    // Moving sideways makes him harder to hit and gets him out of wall corners
    const bool left = static_cast<int>(m_timeInState / STRAFE_TIME) % 2 == 0;
    const sf::Vector2f side(-m_facing.y, m_facing.x);
    setDirection(side * (left ? STRAFE : -STRAFE));

    if (!sees || distance > shootRange() * 1.2f) {
        changeState(BotState::Chase);
        return;
    }

    m_shotTimer -= dt;
    if (m_timeInState > AIM_TIME && m_shotTimer <= 0.f) {
        m_trigger = true;
        m_shotTimer = SHOT_INTERVAL;
    }
}

void Bot::search(const bool sees) {
    if (sees) {
        changeState(BotState::Chase);
        return;
    }

    moveTowards(m_lastSeen, WALK);

    if (m_timeInState > SEARCH_TIME) changeState(BotState::Patrol);
}

void Bot::followPath(const bool sees, const float speed) {
    if (sees) {
        changeState(BotState::Suspicious);
        return;
    }

    const bool arrived = m_nextPoint >= m_path.size();
    if (arrived || m_timeInState > HUNT_TIME) {
        changeState(m_state == BotState::Hunt ? BotState::Search : BotState::Patrol);
        return;
    }

    moveTowards(m_path[m_nextPoint], speed);
    if (length(m_path[m_nextPoint] - getPosition()) < PATH_POINT_DISTANCE) ++m_nextPoint;
}

void Bot::moveAway(const float speed, const BotState after, const float duration) {
    const sf::Vector2f away = getPosition() - m_danger;
    const float distance = length(away);
    const sf::Vector2f direction = distance > 0.001f ? away / distance : m_facing;

    moveTowards(getPosition() + direction * 100.f, speed);
    if (m_timeInState > duration) changeState(after);
}

void Bot::moveTowards(const sf::Vector2f point, const float speedFactor) {
    if (length(point - getPosition()) < ARRIVAL_DISTANCE) {
        stop();
        return;
    }

    lookAt(point);
    setDirection(m_facing * speedFactor);
}

void Bot::lookAt(const sf::Vector2f point) {
    const sf::Vector2f toPoint = point - getPosition();
    const float distance = length(toPoint);
    if (distance > 0.001f) m_facing = toPoint / distance;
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
        if (dot(m_facing, toTarget / distance) < VIEW_COS) return false;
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
            m_patrolPoint = point;
            return true;
        }
    }
    return false;
}

float Bot::randomBetween(const float min, const float max) {
    return std::uniform_real_distribution(min, max)(m_rng);
}

void Bot::changeState(const BotState newState) {
    m_state = newState;
    m_timeInState = 0.f;
    m_hasPatrolPoint = false;
}
