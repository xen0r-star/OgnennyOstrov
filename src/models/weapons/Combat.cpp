#include "models/weapons/Combat.h"

#include "models/weapons/WeaponAtlas.h"
#include "utils/Geometry.h"
#include <algorithm>
#include <cmath>

/** Shots, projectiles, explosions and effects of the weapons */

namespace {
    constexpr float WALL_MARGIN = 6.f;
    constexpr float SHAKE_DISTANCE = 800.f;

    template <typename T>
    void removeAt(std::vector<T>& list, const std::size_t index) {
        list.erase(list.begin() + static_cast<std::ptrdiff_t>(index));
    }
}

Combat::Combat()
    : m_shakeAmount(0.f),
      m_rng(std::random_device{}()) {}

float Combat::meleeDuration(const Weapons::Weapon& weapon) {
    const float rate = std::max(weapon.fireRate, 0.1f);
    switch (weapon.style) {
        case Style::Swing: return std::clamp(0.55f / rate, 0.12f, 0.32f);
        case Style::Stab:  return std::clamp(0.5f / rate, 0.08f, 0.18f);
        default:           return 0.08f;
    }
}

void Combat::clear() {
    m_projectileList.clear();
    m_effectList.clear();
    m_placedList.clear();
    m_blastList.clear();
    m_meleeList.clear();
    m_shakeAmount = 0.f;
}

void Combat::update(const sf::Time dt, Character& prisoner, const Map& map) {
    const float seconds = dt.asSeconds();
    m_blastList.clear();
    m_meleeList.clear();
    m_playerPosition = prisoner.getPosition();

    handleTrigger(prisoner, map, weaponGeometry(prisoner));
    updateProjectiles(seconds, map);
    updatePlaced(seconds);
    updateEffects(seconds);

    m_shakeAmount *= std::exp(-6.f * seconds);
    if (m_shakeAmount < 0.05f) m_shakeAmount = 0.f;
}

sf::Vector2f Combat::shakeOffset() {
    if (m_shakeAmount <= 0.f) return {0.f, 0.f};
    return {uniform(-m_shakeAmount, m_shakeAmount), uniform(-m_shakeAmount, m_shakeAmount)};
}

float Combat::uniform(const float low, const float high) {
    return std::uniform_real_distribution<float>(low, high)(m_rng);
}

Combat::Effect Combat::makeEffect(const EffectKind kind, const sf::Vector2f position, const float radius, const float duration) {
    Effect e;
    e.kind = kind;
    e.position = position;
    e.radius = radius;
    e.duration = duration;
    e.seed = m_rng();
    return e;
}

std::size_t Combat::countPlaced(const Style style) const {
    return static_cast<std::size_t>(std::count_if(m_placedList.begin(), m_placedList.end(),
        [style](const Placed& p) { return p.style == style; }));
}

Combat::Geometry Combat::weaponGeometry(const Character& prisoner) {
    Geometry geometry;

    const WeaponAtlas::Sprite* sprite = WeaponAtlas::find(prisoner.getWeapon());
    const Weapons::Weapon* weapon = prisoner.getWeaponType();
    if (sprite == nullptr || weapon == nullptr) return geometry;

    geometry.forward = WeaponAtlas::reach(*sprite) * WeaponAtlas::UNIT;
    geometry.lateral = sprite->offset.x * WeaponAtlas::UNIT;

    // Thrown and placed weapons can be used against a wall
    const bool needsRoom = weapon->kind == Weapons::WeaponKind::Melee || weapon->kind == Weapons::WeaponKind::Ranged;
    geometry.blocked = needsRoom && WeaponAtlas::isBlocked(*sprite, prisoner.getWallDistance());

    return geometry;
}

sf::Vector2f Combat::rotated(const sf::Vector2f v, const float degrees) {
    const float rad = degrees / RAD_TO_DEG;
    const float c = std::cos(rad);
    const float s = std::sin(rad);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

bool Combat::isThrown(const Style style) {
    return style == Style::Molotov || style == Style::Dynamite || style == Style::Smoke;
}

// Last point before a wall between the body and the muzzle
sf::Vector2f Combat::safeMuzzle(const sf::Vector2f center, const sf::Vector2f target, const Map& map) {
    sf::Vector2f direction = target - center;
    const float distance = length(direction);
    if (distance < 0.001f) return center;

    direction = direction / distance;
    const float hit = Character::castRay(center, direction, distance, map);
    return hit < distance ? center + direction * std::max(0.f, hit - 3.f) : target;
}

void Combat::handleTrigger(Character& prisoner, const Map& map, const Geometry& geometry) {
    const Weapons::Weapon* weapon = prisoner.getWeaponType();
    if (weapon == nullptr || !prisoner.wantsToFire()) return;

    // The second press on a C4 makes the first one explode
    if (weapon->style == Style::C4 && countPlaced(Style::C4) > 0) {
        detonateAll(Style::C4);
        prisoner.onDetonated(0.5f);
        return;
    }

    if (geometry.blocked || !prisoner.canFire()) return;

    prisoner.onFired();
    fire(prisoner, *weapon, map, geometry);
}

void Combat::fire(const Character& prisoner, const Weapons::Weapon& weapon, const Map& map, const Geometry& geometry) {
    const sf::Vector2f center = prisoner.getPosition();
    const sf::Vector2f aim = prisoner.getAimDirection();
    const sf::Vector2f side(-aim.y, aim.x);
    const float wall = prisoner.getWallDistance();

    // The muzzle must not go through the wall
    const float forward = std::clamp(geometry.forward, 0.f, std::max(0.f, wall - WALL_MARGIN));
    const sf::Vector2f muzzle = safeMuzzle(center, center + aim * forward + side * geometry.lateral, map);
    const float angle = std::atan2(aim.y, aim.x) * RAD_TO_DEG;

    switch (weapon.style) {
        case Style::None:
            break;

        case Style::Swing:
        case Style::Stab:
        case Style::Saw: {
            const float reach = std::min(geometry.forward, wall);
            m_meleeList.push_back({center, aim, reach, weapon.arc, weapon.damage});

            Effect slash = makeEffect(EffectKind::Slash, center, reach, meleeDuration(weapon));
            slash.angle = angle;
            slash.arc = weapon.arc;
            m_effectList.push_back(slash);
            break;
        }

        case Style::Bullet:
        case Style::Pellets:
        case Style::Flame:
        case Style::Rocket:
        case Style::Grenade:
            spawnShots(prisoner, weapon, muzzle, aim, side);
            break;

        case Style::Taser: {
            const float boltLength = std::min(weapon.range, Character::castRay(muzzle, aim, weapon.range, map));
            Effect bolt = makeEffect(EffectKind::Bolt, muzzle, 0.f, 0.18f);
            bolt.target = muzzle + aim * boltLength;
            m_effectList.push_back(bolt);
            // Hits like a stab up to the end of the bolt
            m_meleeList.push_back({center, aim, forward + boltLength, 0.f, weapon.damage});
            addSpark(bolt.target, angle + 180.f, 14.f);
            break;
        }

        case Style::Molotov:
        case Style::Dynamite:
        case Style::Smoke: {
            // Leaves the hand and lands on the mouse
            const float handForward = std::min(40.f, std::max(0.f, wall - WALL_MARGIN));
            const float target = std::clamp(prisoner.getAimDistance(), THROW_MIN_DISTANCE, weapon.range);

            Projectile p;
            p.style = weapon.style;
            p.weaponIndex = prisoner.getWeapon();
            p.position = safeMuzzle(center, center + aim * handForward + side * 10.f, map);
            p.velocity = aim * weapon.speed;
            p.flightTime = std::max(target - handForward, 0.f) / weapon.speed;
            p.fuse = weapon.fuse;
            p.life = 30.f;
            p.blast = weapon.blast;
            p.damage = weapon.damage;
            p.spinRate = uniform(9.f, 15.f) * (uniform(0.f, 1.f) < 0.5f ? -1.f : 1.f);
            m_projectileList.push_back(p);
            break;
        }

        case Style::C4:
        case Style::Mine: {
            Placed item;
            item.style = weapon.style;
            item.weaponIndex = prisoner.getWeapon();
            item.position = center + aim * std::min(55.f, std::max(0.f, wall - 20.f));
            item.rotation = uniform(0.f, 360.f);
            item.armTime = weapon.fuse;
            item.blast = weapon.blast;
            item.damage = weapon.damage;
            m_placedList.push_back(item);
            break;
        }
    }
}

void Combat::spawnShots(const Character& prisoner, const Weapons::Weapon& weapon, const sf::Vector2f muzzle,
                        const sf::Vector2f aim, const sf::Vector2f side) {
    const int count = std::max(weapon.pellets, 1);

    for (int i = 0; i < count; ++i) {
        const sf::Vector2f direction = rotated(aim, uniform(-weapon.spread, weapon.spread));

        Projectile p;
        p.style = weapon.style;
        p.weaponIndex = prisoner.getWeapon();
        p.position = muzzle;
        p.blast = weapon.blast;
        p.damage = weapon.damage;

        float speed = weapon.speed;
        switch (weapon.style) {
            case Style::Pellets:
                speed *= uniform(0.88f, 1.08f);
                p.damage = weapon.damage / static_cast<float>(count);   // shared between the pellets
                p.life = weapon.range / speed;
                break;
            case Style::Flame:
                speed *= uniform(0.85f, 1.1f);
                p.position = muzzle + side * uniform(-4.f, 4.f);
                p.life = weapon.range / speed;
                break;
            case Style::Rocket:
                p.maxSpeed = speed;
                p.accel = 2600.f;
                speed = 300.f;   // starts slowly then accelerates
                p.life = weapon.range / (p.maxSpeed * 0.75f);
                break;
            default:
                p.life = weapon.range / speed;
                break;
        }
        p.velocity = direction * speed;
        m_projectileList.push_back(p);
    }
}

float Combat::hitCharacter(const sf::Vector2f center, const float radius) {
    float damage = 0.f;

    for (std::size_t i = 0; i < m_projectileList.size();) {
        const Projectile& p = m_projectileList[i];

        const bool canHit = p.style == Style::Bullet || p.style == Style::Pellets || p.style == Style::Flame ||
                            p.style == Style::Rocket || p.style == Style::Grenade;

        if (!canHit || length(p.position - center) > radius) {
            ++i;
            continue;
        }

        if (p.style == Style::Rocket || p.style == Style::Grenade) {
            explode(p.position, p.blast, p.damage);   // the blast does the damage
        } else {
            damage += p.damage;
        }
        removeAt(m_projectileList, i);
    }
    return damage;
}

void Combat::updateProjectiles(const float seconds, const Map& map) {
    for (std::size_t i = 0; i < m_projectileList.size();) {
        Projectile& p = m_projectileList[i];
        const float previousAge = p.age;
        p.age += seconds;

        if (p.accel > 0.f) {
            const float speed = std::min(length(p.velocity) + p.accel * seconds, p.maxSpeed);
            p.velocity = p.velocity / std::max(length(p.velocity), 0.001f) * speed;
        }

        // Thrown objects only move until they land
        float movingTime = seconds;
        if (isThrown(p.style)) movingTime = std::clamp(p.flightTime - previousAge, 0.f, seconds);

        sf::Vector2f direction(0.f, 0.f);
        bool hitWall = false;
        const float speed = length(p.velocity);
        if (speed > 0.f && movingTime > 0.f) {
            direction = p.velocity / speed;
            const float step = speed * movingTime;
            const float hit = Character::castRay(p.position, direction, step, map);
            if (hit < step) {
                p.position += direction * std::max(0.f, hit - 1.f);
                hitWall = true;
            } else {
                p.position += direction * step;
            }
            p.spin += p.spinRate * movingTime;
        }

        bool remove = false;
        switch (p.style) {
            case Style::Bullet:
            case Style::Pellets:
                if (hitWall) {
                    addSpark(p.position, std::atan2(-direction.y, -direction.x) * RAD_TO_DEG, 10.f);
                    remove = true;
                } else if (p.age >= p.life) {
                    remove = true;
                }
                break;

            case Style::Flame:
                remove = hitWall || p.age >= p.life;
                break;

            case Style::Rocket:
            case Style::Grenade:
                if (hitWall || p.age >= p.life) {
                    explode(p.position, p.blast, p.damage);
                    remove = true;
                } else if (p.style == Style::Rocket) {
                    p.trailTimer += seconds;
                    while (p.trailTimer >= 0.02f) {
                        p.trailTimer -= 0.02f;
                        if (m_effectList.size() < MAX_EFFECTS) {
                            m_effectList.push_back(makeEffect(EffectKind::SmokePuff, p.position - direction * 8.f, 15.f, 0.55f));
                        }
                    }
                }
                break;

            case Style::Molotov:
            case Style::Dynamite:
            case Style::Smoke:
                if (hitWall) {
                    p.flightTime = p.age;
                    p.velocity = {0.f, 0.f};
                }
                if (p.age >= p.flightTime && p.age >= p.fuse) {   // landed and ready to explode
                    if (p.style == Style::Molotov) addFire(p.position, p.blast, p.damage);
                    else if (p.style == Style::Dynamite) explode(p.position, p.blast, p.damage);
                    else addSmoke(p.position, p.blast);
                    remove = true;
                }
                break;

            default:
                remove = true;
                break;
        }

        if (remove) removeAt(m_projectileList, i);
        else ++i;
    }
}

void Combat::updatePlaced(const float seconds) {
    for (Placed& item : m_placedList) item.age += seconds;
    triggerMines(m_playerPosition);
}

void Combat::triggerMines(const sf::Vector2f position) {
    for (std::size_t i = 0; i < m_placedList.size();) {
        const Placed item = m_placedList[i];
        const bool armed = item.age >= item.armTime;
        if (item.style == Style::Mine && armed && length(position - item.position) < MINE_TRIGGER_RADIUS) {
            removeAt(m_placedList, i);
            explode(item.position, item.blast, item.damage, true);
        } else {
            ++i;
        }
    }
}

bool Combat::smokeBetween(const sf::Vector2f from, const sf::Vector2f to) const {
    const sf::Vector2f line = to - from;
    const float lengthSquared = line.x * line.x + line.y * line.y;

    for (const Effect& e : m_effectList) {
        if (e.kind != EffectKind::Smoke) continue;
        if (e.age < 0.5f || e.age > e.duration - 1.5f) continue;   // still too thin or already fading

        // Closest point of the line to the center of the smoke
        const sf::Vector2f toSmoke = e.position - from;
        float t = 0.f;
        if (lengthSquared > 0.f) t = std::clamp((toSmoke.x * line.x + toSmoke.y * line.y) / lengthSquared, 0.f, 1.f);

        if (length(from + line * t - e.position) < e.radius) return true;
    }
    return false;
}

void Combat::updateEffects(const float seconds) {
    for (Effect& e : m_effectList) {
        e.age += seconds;
        // A fire makes a small blast every frame
        if (e.kind == EffectKind::Fire) m_blastList.push_back({e.position, e.radius, e.damage * seconds, false});
    }
    m_effectList.erase(std::remove_if(m_effectList.begin(), m_effectList.end(),
                     [](const Effect& e) { return e.age >= e.duration; }), m_effectList.end());
}

void Combat::detonateAll(const Style style) {
    for (std::size_t i = 0; i < m_placedList.size();) {
        if (m_placedList[i].style == style) {
            const Placed item = m_placedList[i];
            removeAt(m_placedList, i);
            explode(item.position, item.blast, item.damage);
        } else {
            ++i;
        }
    }
}

void Combat::explode(const sf::Vector2f position, const float radius, const float damage, const bool hurtsOwner) {
    m_effectList.push_back(makeEffect(EffectKind::Explosion, position, radius, 0.5f));
    m_effectList.push_back(makeEffect(EffectKind::Scorch, position, radius * 0.8f, 14.f));
    m_blastList.push_back({position, radius, damage, hurtsOwner});

    const float proximity = std::clamp(1.f - length(m_playerPosition - position) / SHAKE_DISTANCE, 0.f, 1.f);
    m_shakeAmount = std::max(m_shakeAmount, radius * 0.1f * proximity);
}

void Combat::addFire(const sf::Vector2f position, const float radius, const float damage) {
    Effect fire = makeEffect(EffectKind::Fire, position, radius, 6.f);
    fire.damage = damage;
    m_effectList.push_back(fire);
}

void Combat::addSmoke(const sf::Vector2f position, const float radius) {
    m_effectList.push_back(makeEffect(EffectKind::Smoke, position, radius, 9.f));
}

void Combat::addSpark(const sf::Vector2f position, const float angle, const float size) {
    Effect spark = makeEffect(EffectKind::Spark, position, size, 0.18f);
    spark.angle = angle;
    m_effectList.push_back(spark);
}
