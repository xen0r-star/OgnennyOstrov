#include "models/entities/Character.h"

#include "core/Config.h"
#include "models/map/Hitbox.h"
#include "utils/Geometry.h"
#include <algorithm>
#include <cmath>

/** Moves, collisions and weapon use of a character */

Character::Character() : Character(sf::Vector2f(0.f, 0.f)) {}

Character::Character(const sf::Vector2f position)
    : Entity(position),
      m_direction(0.f, 0.f),
      m_aimDirection(0.f, 1.f),
      m_aimDistance(0.f),
      m_wallDistance(WALL_PROBE_LENGTH),
      m_weapon(-1),
      m_weaponState(),
      m_triggerHeld(false),
      m_triggerPressed(false),
      m_reloadDuration(0.f),
      m_shotAge(NO_SHOT_YET),
      m_shotCount(0),
      m_revealTime(0.f),
      m_spotCooldown(0.f) {}

Character::Character(const Character& other)
    : Entity(other),
      m_direction(other.m_direction),
      m_aimDirection(other.m_aimDirection),
      m_aimDistance(other.m_aimDistance),
      m_wallDistance(other.m_wallDistance),
      m_weapon(other.m_weapon),
      m_weaponState(other.m_weaponState),
      m_triggerHeld(other.m_triggerHeld),
      m_triggerPressed(other.m_triggerPressed),
      m_reloadDuration(other.m_reloadDuration),
      m_shotAge(other.m_shotAge),
      m_shotCount(other.m_shotCount),
      m_revealTime(other.m_revealTime),
      m_spotCooldown(other.m_spotCooldown) {}

Character& Character::operator=(const Character& other) {
    if (this == &other) return *this;

    Entity::operator=(other);
    m_direction = other.m_direction;
    m_aimDirection = other.m_aimDirection;
    m_aimDistance = other.m_aimDistance;
    m_wallDistance = other.m_wallDistance;
    m_weapon = other.m_weapon;
    m_weaponState = other.m_weaponState;
    m_triggerHeld = other.m_triggerHeld;
    m_triggerPressed = other.m_triggerPressed;
    m_reloadDuration = other.m_reloadDuration;
    m_shotAge = other.m_shotAge;
    m_shotCount = other.m_shotCount;
    m_revealTime = other.m_revealTime;
    m_spotCooldown = other.m_spotCooldown;

    return *this;
}

Character::~Character() = default;

void Character::setDirection(const sf::Vector2f newDirection) {
    m_direction = newDirection;
}

void Character::setAimDirection(const sf::Vector2f newAimDirection) {
    m_aimDistance = length(newAimDirection);
    if (m_aimDistance < 0.0001f) return;

    m_aimDirection = newAimDirection / m_aimDistance;
}

void Character::setWeapon(const int index) {
    const bool exists = index >= 0 && index < static_cast<int>(Weapons::ALL.size());

    m_weapon = exists ? index : -1;
    m_weaponState = m_weapon >= 0 ? Weapons::WeaponState(*Weapons::ALL[m_weapon]) : Weapons::WeaponState();
    m_reloadDuration = 0.f;
    m_shotAge = NO_SHOT_YET;
    m_triggerPressed = false;
}

const Weapons::Weapon* Character::getWeaponType() const {
    return m_weapon >= 0 ? Weapons::ALL[m_weapon] : nullptr;
}

void Character::setTrigger(const bool held) {
    if (held && !m_triggerHeld) m_triggerPressed = true;
    if (!held) m_triggerPressed = false;
    m_triggerHeld = held;
}

bool Character::wantsToFire() const {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr) return false;
    return type->automatic ? m_triggerHeld : m_triggerPressed;
}

bool Character::canFire() const {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr) return false;
    return m_weaponState.cooldown <= 0.f && m_weaponState.reload <= 0.f &&
           (type->magazine == 0 || m_weaponState.ammo > 0);
}

void Character::onFired() {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr) return;

    if (type->magazine > 0) --m_weaponState.ammo;
    m_weaponState.cooldown += 1.f / std::max(type->fireRate, 0.01f);
    m_triggerPressed = false;
    m_shotAge = 0.f;
    ++m_shotCount;

    if (type->magazine > 0 && m_weaponState.ammo <= 0) startReload();
}

void Character::onDetonated(const float cooldown) {
    m_weaponState.cooldown = cooldown;
    m_triggerPressed = false;
    m_shotAge = 0.f;
    ++m_shotCount;
}

void Character::startReload() {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr || type->magazine <= 0) return;
    if (m_weaponState.reload > 0.f || m_weaponState.ammo >= type->magazine) return;

    m_weaponState.reload = std::max(type->reloadTime, 0.05f);
    m_reloadDuration = m_weaponState.reload;
}

float Character::getReloadProgress() const {
    if (m_weaponState.reload <= 0.f || m_reloadDuration <= 0.f) return 0.f;
    return std::clamp(1.f - m_weaponState.reload / m_reloadDuration, 0.f, 1.f);
}

void Character::updateWeapon(const float seconds) {
    // A small negative cooldown keeps the right fire rate when it does not match the frame rate
    m_weaponState.cooldown = std::max(m_weaponState.cooldown - seconds, -seconds);
    m_shotAge = std::min(m_shotAge + seconds, NO_SHOT_YET);

    if (m_weaponState.reload > 0.f) {
        m_weaponState.reload -= seconds;
        if (m_weaponState.reload <= 0.f) {
            m_weaponState.reload = 0.f;
            const Weapons::Weapon* type = getWeaponType();
            m_weaponState.ammo = type != nullptr ? type->magazine : 0;
        }
    }
}

void Character::reveal() {
    m_revealTime = REVEAL_DURATION;
}

void Character::spot() {
    reveal();
    m_spotCooldown = SPOT_COOLDOWN;
}

void Character::update(const sf::Time dt, const Map& map) {
    m_revealTime = std::max(0.f, m_revealTime - dt.asSeconds());
    m_spotCooldown = std::max(0.f, m_spotCooldown - dt.asSeconds());

    // One axis at a time, so he slides along the walls
    const sf::Vector2f move = m_direction * m_speed * dt.asSeconds();

    sf::Vector2f next = m_position;
    next.x += move.x;
    if (canStandAt(next, map)) {
        m_position.x = next.x;
    }

    next = m_position;
    next.y += move.y;
    if (canStandAt(next, map)) {
        m_position.y = next.y;
    }

    updateWallDistance(map);
    updateWeapon(dt.asSeconds());
}

float Character::castRay(const sf::Vector2f origin, const sf::Vector2f direction, const float maxDistance, const Map& map) {
    if (map.width <= 0 || map.height <= 0) return maxDistance;

    const sf::Vector2f end = origin + direction * maxDistance;

    const int minX = std::clamp(static_cast<int>(std::floor(std::min(origin.x, end.x) / TILE_STEP)) - 1, 0, map.width - 1);
    const int maxX = std::clamp(static_cast<int>(std::floor(std::max(origin.x, end.x) / TILE_STEP)) + 1, 0, map.width - 1);
    const int minY = std::clamp(static_cast<int>(std::floor(std::min(origin.y, end.y) / TILE_STEP)) - 1, 0, map.height - 1);
    const int maxY = std::clamp(static_cast<int>(std::floor(std::max(origin.y, end.y) / TILE_STEP)) + 1, 0, map.height - 1);

    float nearest = maxDistance;
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            for (const Hitbox::Polygon& polygon : map.cells[y][x].hitboxes) {
                nearest = std::min(nearest, Hitbox::rayDistance(origin, direction, nearest, polygon));
            }
        }
    }
    return nearest;
}

void Character::updateWallDistance(const Map& map) {
    const sf::Vector2f side(-m_aimDirection.y, m_aimDirection.x);

    float nearest = WALL_PROBE_LENGTH;
    for (const float lateral : {-WALL_PROBE_SPREAD, 0.f, WALL_PROBE_SPREAD}) {
        nearest = std::min(nearest, castRay(m_position + side * lateral, m_aimDirection, nearest, map));
    }
    m_wallDistance = nearest;
}

sf::Vector2f Character::pushBy(const sf::Vector2f offset, const Map& map) {
    const sf::Vector2f start = m_position;

    sf::Vector2f next = m_position;
    next.x += offset.x;
    if (canStandAt(next, map)) m_position.x = next.x;

    next = m_position;
    next.y += offset.y;
    if (canStandAt(next, map)) m_position.y = next.y;

    return m_position - start;
}

bool Character::canStandAt(const sf::Vector2f pos, const Map& map) {
    if (pos.x - HITBOX_RADIUS < 0.f || pos.y - HITBOX_RADIUS < 0.f ||
        pos.x + HITBOX_RADIUS > static_cast<float>(map.width * TILE_STEP) ||
        pos.y + HITBOX_RADIUS > static_cast<float>(map.height * TILE_STEP)) {
        return false;
    }

    const int cellX = static_cast<int>(std::floor(pos.x / TILE_STEP));
    const int cellY = static_cast<int>(std::floor(pos.y / TILE_STEP));

    for (int y = std::max(cellY - 1, 0); y <= std::min(cellY + 1, map.height - 1); ++y) {
        for (int x = std::max(cellX - 1, 0); x <= std::min(cellX + 1, map.width - 1); ++x) {
            for (const Hitbox::Polygon& polygon : map.cells[y][x].hitboxes) {
                if (Hitbox::circleTouchesPolygon(pos, HITBOX_RADIUS, polygon)) {
                    return false;
                }
            }
        }
    }
    return true;
}

sf::Vector2f Character::cellCenter(const int cellX, const int cellY) {
    return {
        (static_cast<float>(cellX) + 0.5f) * TILE_STEP,
        (static_cast<float>(cellY) + 0.5f) * TILE_STEP
    };
}

bool Character::canStandInCell(const int cellX, const int cellY, const Map& map) const {
    if (cellX < 0 || cellY < 0 || cellX >= map.width || cellY >= map.height) return false;
    return canStandAt(cellCenter(cellX, cellY), map);
}

bool Character::canWalkToNeighborCell(const int cellX, const int cellY, const int dx, const int dy, const Map& map) const {
    constexpr int STEPS = TILE_STEP / 10;
    const sf::Vector2f from = cellCenter(cellX, cellY);
    const sf::Vector2f to = cellCenter(cellX + dx, cellY + dy);

    for (int i = 0; i <= STEPS; ++i) {
        const float t = static_cast<float>(i) / STEPS;
        const sf::Vector2f pos(from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t);
        if (!canStandAt(pos, map)) return false;
    }
    return true;
}

// Counts the cells that can be reached on foot from the start
int Character::floodFillCells(const int startX, const int startY, const Map& map, std::vector<char>& visited) const {
    std::vector stack{startY * map.width + startX};
    visited[stack.back()] = 1;
    int count = 0;

    while (!stack.empty()) {
        const int current = stack.back();
        stack.pop_back();
        ++count;

        const int x = current % map.width;
        const int y = current / map.width;

        for (int k = 0; k < 4; ++k) {
            constexpr int DX[] = {1, -1, 0, 0};
            constexpr int DY[] = {0, 0, 1, -1};

            const int nx = x + DX[k];
            const int ny = y + DY[k];
            if (nx < 0 || ny < 0 || nx >= map.width || ny >= map.height) continue;

            const int next = ny * map.width + nx;
            if (visited[next]) continue;
            if (!canWalkToNeighborCell(x, y, DX[k], DY[k], map)) continue;
            visited[next] = 1;
            stack.push_back(next);
        }
    }
    return count;
}

bool Character::moveToNearestFreeSpot(const sf::Vector2f target, const Map& map) {
    const int startX = static_cast<int>(std::floor(target.x / TILE_STEP));
    const int startY = static_cast<int>(std::floor(target.y / TILE_STEP));
    const int maxRadius = std::max(map.width, map.height);

    int standable = 0;
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            if (canStandInCell(x, y, map)) ++standable;
        }
    }

    std::vector<char> visited(static_cast<std::size_t>(map.width) * map.height, 0);
    bool hasFallback = false;
    sf::Vector2f fallback;

    for (int radius = 0; radius <= maxRadius; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (std::max(std::abs(dx), std::abs(dy)) != radius) continue;

                const int cellX = startX + dx;
                const int cellY = startY + dy;
                if (!canStandInCell(cellX, cellY, map)) continue;

                if (!hasFallback) {
                    hasFallback = true;
                    fallback = cellCenter(cellX, cellY);
                }

                if (visited[cellY * map.width + cellX]) continue;

                // Skips the closed areas, a good spot can reach at least half of the map
                if (floodFillCells(cellX, cellY, map, visited) * 2 >= standable) {
                    m_position = cellCenter(cellX, cellY);
                    return true;
                }
            }
        }
    }

    if (hasFallback) {
        m_position = fallback;
        return true;
    }
    return false;
}

bool Character::isHidden(const Map& map) const {
    const int cellX = static_cast<int>(std::floor(m_position.x / TILE_STEP));
    const int cellY = static_cast<int>(std::floor(m_position.y / TILE_STEP));

    for (int y = std::max(cellY - 1, 0); y <= std::min(cellY + 1, map.height - 1); ++y) {
        for (int x = std::max(cellX - 1, 0); x <= std::min(cellX + 1, map.width - 1); ++x) {
            for (const GameMap::HideZone& zone : map.cells[y][x].hideZones) {
                const float dx = m_position.x - zone.x;
                const float dy = m_position.y - zone.y;
                if (dx * dx + dy * dy < zone.radius * zone.radius) return true;
            }
        }
    }
    return false;
}
