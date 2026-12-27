#include "models/entities/Prisoner.h"
#include "core/Config.h"
#include "models/map/Tile.h"
#include "models/map/Hitbox.h"
#include <cmath>
#include <algorithm>

Prisoner::Prisoner(const sf::Vector2f position) : position(position) {}

const sf::Vector2f& Prisoner::getPosition() const {
    return position;
}

void Prisoner::setDirection(const sf::Vector2f newDirection) {
    direction = newDirection;
}

const sf::Vector2f& Prisoner::getAimDirection() const {
    return aimDirection;
}

void Prisoner::setAimDirection(const sf::Vector2f newAimDirection) {
    const float length = std::sqrt(newAimDirection.x * newAimDirection.x + newAimDirection.y * newAimDirection.y);
    aimDistance = length;
    if (length < 0.0001f) return;

    aimDirection = newAimDirection / length;
}

void Prisoner::setWeapon(const int w) {
    weapon = (w >= 0 && w < static_cast<int>(Weapons::ALL.size())) ? w : -1;
    weaponState = weapon >= 0 ? Weapons::WeaponState(*Weapons::ALL[weapon]) : Weapons::WeaponState();
    reloadDuration = 0.f;
    shotAge = NO_SHOT_YET;
    triggerPressed = false;
}

const Weapons::Weapon* Prisoner::getWeaponType() const {
    return weapon >= 0 ? Weapons::ALL[weapon] : nullptr;
}

void Prisoner::setTrigger(const bool held) {
    if (held && !triggerHeld) triggerPressed = true;
    if (!held) triggerPressed = false;
    triggerHeld = held;
}

bool Prisoner::wantsToFire() const {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr) return false;
    return type->automatic ? triggerHeld : triggerPressed;
}

bool Prisoner::canFire() const {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr) return false;
    return weaponState.cooldown <= 0.f && weaponState.reload <= 0.f &&
           (type->magazine == 0 || weaponState.ammo > 0);
}

void Prisoner::onFired() {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr) return;

    if (type->magazine > 0) --weaponState.ammo;
    // Added, not replaced: keeps the time passed since the cooldown ended, so the fire rate does not depend on the FPS
    weaponState.cooldown += 1.f / std::max(type->fireRate, 0.01f);
    triggerPressed = false;
    shotAge = 0.f;
    ++shotCount;

    if (type->magazine > 0 && weaponState.ammo <= 0) startReload();   // empty: reload by itself
}

void Prisoner::onDetonated(const float cooldown) {
    weaponState.cooldown = cooldown;
    triggerPressed = false;
    shotAge = 0.f;
    ++shotCount;
}

void Prisoner::startReload() {
    const Weapons::Weapon* type = getWeaponType();
    if (type == nullptr || type->magazine <= 0) return;
    if (weaponState.reload > 0.f || weaponState.ammo >= type->magazine) return;

    weaponState.reload = std::max(type->reloadTime, 0.05f);
    reloadDuration = weaponState.reload;
}

float Prisoner::getReloadProgress() const {
    if (weaponState.reload <= 0.f || reloadDuration <= 0.f) return 0.f;
    return std::clamp(1.f - weaponState.reload / reloadDuration, 0.f, 1.f);
}

void Prisoner::updateWeapon(const float seconds) {
    weaponState.cooldown = std::max(weaponState.cooldown - seconds, -seconds);   // below 0: carried to the next shot
    shotAge = std::min(shotAge + seconds, NO_SHOT_YET);

    if (weaponState.reload > 0.f) {
        weaponState.reload -= seconds;
        if (weaponState.reload <= 0.f) {
            weaponState.reload = 0.f;
            const Weapons::Weapon* type = getWeaponType();
            weaponState.ammo = type != nullptr ? type->magazine : 0;
        }
    }
}

void Prisoner::reveal() {
    revealTime = REVEAL_DURATION;
}

void Prisoner::spot() {
    reveal();
    spotCooldown = SPOT_COOLDOWN;
}

void Prisoner::update(const sf::Time dt, const Map& map) {
    revealTime = std::max(0.f, revealTime - dt.asSeconds());
    spotCooldown = std::max(0.f, spotCooldown - dt.asSeconds());

    const sf::Vector2f move = direction * speed * dt.asSeconds();

    // X-axis first
    sf::Vector2f next = position;
    next.x += move.x;
    if (canStandAt(next, map)) {
        position.x = next.x;
    }

    // Y-axis second
    next = position;
    next.y += move.y;
    if (canStandAt(next, map)) {
        position.y = next.y;
    }

    updateWallDistance(map);
    updateWeapon(dt.asSeconds());
}

// Nearest obstacle on the segment [origin, origin + direction * maxDistance]
float Prisoner::castRay(const sf::Vector2f origin, const sf::Vector2f direction, const float maxDistance, const Map& map) {
    if (map.width <= 0 || map.height <= 0) return maxDistance;

    const sf::Vector2f end = origin + direction * maxDistance;

    // Cells crossed by the ray, plus one around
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

// 3 parallel rays (left, center, right) so a wall corner next to the weapon is seen too
void Prisoner::updateWallDistance(const Map& map) {
    const sf::Vector2f side(-aimDirection.y, aimDirection.x);

    float nearest = WALL_PROBE_LENGTH;
    for (const float lateral : {-WALL_PROBE_SPREAD, 0.f, WALL_PROBE_SPREAD}) {
        nearest = std::min(nearest, castRay(position + side * lateral, aimDirection, nearest, map));
    }
    wallDistance = nearest;
}


// Moves the prisoner by "offset" without entering a wall. Returns how much he really moved.
sf::Vector2f Prisoner::pushBy(const sf::Vector2f offset, const Map& map) {
    const sf::Vector2f start = position;

    sf::Vector2f next = position;
    next.x += offset.x;
    if (canStandAt(next, map)) position.x = next.x;

    next = position;
    next.y += offset.y;
    if (canStandAt(next, map)) position.y = next.y;

    return position - start;
}

void Prisoner::takeDamage(const float amount) {
    health = std::max(0.f, health - amount);
}

bool Prisoner::canStandAt(const sf::Vector2f pos, const Map& map) {
    // Outside of the map: forbidden
    if (pos.x - HITBOX_RADIUS < 0.f || pos.y - HITBOX_RADIUS < 0.f ||
        pos.x + HITBOX_RADIUS > static_cast<float>(map.width * TILE_STEP) ||
        pos.y + HITBOX_RADIUS > static_cast<float>(map.height * TILE_STEP)) {
        return false;
    }

    // We only check the cell of the prisoner and its 8 neighbours
    const int cellX = static_cast<int>(std::floor(pos.x / TILE_STEP));
    const int cellY = static_cast<int>(std::floor(pos.y / TILE_STEP));

    for (int y = std::max(cellY - 1, 0); y <= std::min(cellY + 1, map.height - 1); ++y) {
        for (int x = std::max(cellX - 1, 0); x <= std::min(cellX + 1, map.width - 1); ++x) {
            for (const Hitbox::Polygon& polygon : map.cells[y][x].hitboxes) {
                if (Hitbox::circleTouchesPolygon(pos, HITBOX_RADIUS, polygon)) {
                    return false;   // one shape touched is enough
                }
            }
        }
    }
    return true;
}

sf::Vector2f Prisoner::cellCenter(const int cellX, const int cellY) {
    return {
        (static_cast<float>(cellX) + 0.5f) * TILE_STEP,
        (static_cast<float>(cellY) + 0.5f) * TILE_STEP
    };
}

bool Prisoner::canStandInCell(const int cellX, const int cellY, const Map& map) const {
    if (cellX < 0 || cellY < 0 || cellX >= map.width || cellY >= map.height) return false;
    return canStandAt(cellCenter(cellX, cellY), map);
}

// Tests every 10 px so a thin obstacle (closed door) can't slip between two tests
bool Prisoner::canWalkToNeighborCell(const int cellX, const int cellY, const int dx, const int dy, const Map& map) const {
    constexpr int steps = TILE_STEP / 10;   // one test every 10 px
    const sf::Vector2f from = cellCenter(cellX, cellY);
    const sf::Vector2f to = cellCenter(cellX + dx, cellY + dy);

    for (int i = 0; i <= steps; ++i) {
        const float t = static_cast<float>(i) / steps;
        const sf::Vector2f pos(from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t);
        if (!canStandAt(pos, map)) return false;
    }
    return true;
}

int Prisoner::floodFillCells(const int startX, const int startY, const Map& map, std::vector<char>& visited) const {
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
            constexpr int dy[] = {0, 0, 1, -1};
            constexpr int dx[] = {1, -1, 0, 0};

            const int nx = x + dx[k];
            const int ny = y + dy[k];
            if (nx < 0 || ny < 0 || nx >= map.width || ny >= map.height) continue;

            const int next = ny * map.width + nx;
            if (visited[next]) continue;
            if (!canWalkToNeighborCell(x, y, dx[k], dy[k], map)) continue;
            visited[next] = 1;
            stack.push_back(next);
        }
    }
    return count;
}

bool Prisoner::moveToNearestFreeSpot(const sf::Vector2f target, const Map& map) {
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

                // At least half of the walkable cells = main area, not a closed room
                if (floodFillCells(cellX, cellY, map, visited) * 2 >= standable) {
                    position = cellCenter(cellX, cellY);
                    return true;
                }
            }
        }
    }

    if (hasFallback) {
        position = fallback;
        return true;
    }
    return false;
}

bool Prisoner::isHidden(const Map& map) const {
    const int cellX = static_cast<int>(std::floor(position.x / TILE_STEP));
    const int cellY = static_cast<int>(std::floor(position.y / TILE_STEP));

    // A big bush can spill over onto the neighbouring cells
    for (int y = std::max(cellY - 1, 0); y <= std::min(cellY + 1, map.height - 1); ++y) {
        for (int x = std::max(cellX - 1, 0); x <= std::min(cellX + 1, map.width - 1); ++x) {
            for (const GameMap::HideZone& zone : map.cells[y][x].hideZones) {
                const float dx = position.x - zone.x;
                const float dy = position.y - zone.y;
                if (dx * dx + dy * dy < zone.radius * zone.radius) return true;
            }
        }
    }
    return false;
}
