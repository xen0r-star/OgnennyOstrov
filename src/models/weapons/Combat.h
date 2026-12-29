#ifndef OGNENNYOSTROV_COMBAT_H
#define OGNENNYOSTROV_COMBAT_H

#include "models/entities/Character.h"
#include "models/weapons/Weapons.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>
#include <vector>

/** Everything the weapons create in the world, like bullets, explosions and mines */

class Combat {
public:
    using Style = Weapons::AttackStyle;

    struct Projectile {
        Style style = Style::Bullet;
        int weaponIndex = -1;
        sf::Vector2f position;
        sf::Vector2f velocity;
        float age = 0.f;
        float life = 1.f;
        float damage = 0.f;
        float blast = 0.f;
        float accel = 0.f;
        float maxSpeed = 0.f;
        float flightTime = 0.f;   // thrown objects stop moving after this time
        float fuse = 0.f;
        float spin = 0.f;
        float spinRate = 0.f;
        float trailTimer = 0.f;
    };

    enum class EffectKind { Explosion, Scorch, Fire, Smoke, SmokePuff, Spark, Slash, Bolt };

    struct Effect {
        EffectKind kind = EffectKind::Spark;
        sf::Vector2f position;
        sf::Vector2f target;   // other end of a bolt
        float radius = 0.f;
        float age = 0.f;
        float duration = 1.f;
        float angle = 0.f;
        float arc = 0.f;   // 0 for a stab
        unsigned seed = 0;
        float damage = 0.f;   // per second for a fire
    };

    // Mine or C4 on the ground
    struct Placed {
        Style style = Style::Mine;
        int weaponIndex = -1;
        sf::Vector2f position;
        float rotation = 0.f;
        float age = 0.f;
        float armTime = 0.f;
        float blast = 0.f;
        float damage = 0.f;
    };

    // A mine also hurts the one who placed it
    struct Blast {
        sf::Vector2f position;
        float radius;
        float damage;
        bool hurtsOwner;
    };

    struct MeleeHit {
        sf::Vector2f origin;
        sf::Vector2f direction;
        float reach;
        float arc;
        float damage;
    };

    static constexpr float MINE_TRIGGER_RADIUS = 26.f;
    static constexpr float THROW_MIN_DISTANCE = 80.f;
    static constexpr std::size_t MAX_EFFECTS = 900;

    Combat();

    // Duration of the attack in seconds, the animation uses it too
    static float meleeDuration(const Weapons::Weapon& weapon);

    void clear();
    void update(sf::Time dt, Character& prisoner, const Map& map);
    sf::Vector2f shakeOffset();

    // Removes the projectiles inside this circle and returns their damage
    float hitCharacter(sf::Vector2f center, float radius);

    void triggerMines(sf::Vector2f position);

    [[nodiscard]] bool smokeBetween(sf::Vector2f from, sf::Vector2f to) const;

    [[nodiscard]] const std::vector<Projectile>& projectiles() const { return m_projectileList; }
    [[nodiscard]] const std::vector<Effect>& effects() const { return m_effectList; }
    [[nodiscard]] const std::vector<Placed>& placed() const { return m_placedList; }
    [[nodiscard]] const std::vector<Blast>& blasts() const { return m_blastList; }
    [[nodiscard]] const std::vector<MeleeHit>& meleeHits() const { return m_meleeList; }

private:
    // Place of the muzzle from the center of the character
    struct Geometry {
        float forward = 0.f;
        float lateral = 0.f;
        bool blocked = false;
    };

    std::vector<Projectile> m_projectileList;
    std::vector<Effect> m_effectList;
    std::vector<Placed> m_placedList;
    std::vector<Blast> m_blastList;
    std::vector<MeleeHit> m_meleeList;
    sf::Vector2f m_playerPosition;
    float m_shakeAmount;
    std::mt19937 m_rng;

    float uniform(float low, float high);
    Effect makeEffect(EffectKind kind, sf::Vector2f position, float radius, float duration);
    std::size_t countPlaced(Style style) const;

    static Geometry weaponGeometry(const Character& prisoner);
    static sf::Vector2f rotated(sf::Vector2f v, float degrees);
    static bool isThrown(Style style);
    static sf::Vector2f safeMuzzle(sf::Vector2f center, sf::Vector2f target, const Map& map);

    void handleTrigger(Character& prisoner, const Map& map, const Geometry& geometry);
    void fire(const Character& prisoner, const Weapons::Weapon& weapon, const Map& map, const Geometry& geometry);
    void spawnShots(const Character& prisoner, const Weapons::Weapon& weapon, sf::Vector2f muzzle,
                    sf::Vector2f aim, sf::Vector2f side);

    void updateProjectiles(float seconds, const Map& map);
    void updatePlaced(float seconds);
    void updateEffects(float seconds);
    void detonateAll(Style style);

    void explode(sf::Vector2f position, float radius, float damage, bool hurtsOwner = false);
    void addFire(sf::Vector2f position, float radius, float damage);
    void addSmoke(sf::Vector2f position, float radius);
    void addSpark(sf::Vector2f position, float angle, float size);
};

#endif // OGNENNYOSTROV_COMBAT_H
