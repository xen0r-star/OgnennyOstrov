#ifndef OGNENNYOSTROV_COMBAT_H
#define OGNENNYOSTROV_COMBAT_H

#include "models/entities/Character.h"
#include "models/weapons/Weapons.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <random>
#include <vector>

// Everything the weapons create in the world (model only, CombatView draws it)
class Combat {
public:
    using Style = Weapons::AttackStyle;

    // What Game knows about the weapon sprite (px)
    struct Geometry {
        float forward = 0.f;    // center of the player -> tip of the weapon
        float lateral = 0.f;    // weapon axis, to the right of the player
        bool blocked = false;   // weapon raised against a wall: no attack
    };

    struct Projectile {
        Style style = Style::Bullet;
        int weaponIndex = -1;
        sf::Vector2f position;
        sf::Vector2f velocity;
        float age = 0.f;
        float life = 1.f;
        float damage = 0.f;
        float blast = 0.f;
        float accel = 0.f;          // rocket
        float maxSpeed = 0.f;       // rocket
        float flightTime = 0.f;     // thrown objects only move during this time
        float fuse = 0.f;
        float spin = 0.f;           // radians
        float spinRate = 0.f;
        float trailTimer = 0.f;
    };

    enum class EffectKind { Explosion, Scorch, Fire, Smoke, SmokePuff, Spark, Slash, Bolt };

    struct Effect {
        EffectKind kind = EffectKind::Spark;
        sf::Vector2f position;
        sf::Vector2f target;        // Bolt: other end
        float radius = 0.f;
        float age = 0.f;
        float duration = 1.f;
        float angle = 0.f;          // degrees
        float arc = 0.f;            // degrees, 0 = thrust
        unsigned seed = 0;
        float damage = 0.f;         // Fire: damage per second
    };

    struct Placed {                 // mine or C4 on the ground
        Style style = Style::Mine;
        int weaponIndex = -1;
        sf::Vector2f position;
        float rotation = 0.f;       // degrees
        float age = 0.f;
        float armTime = 0.f;
        float blast = 0.f;
        float damage = 0.f;
    };

    // hurtsOwner: also hurts the one who used the weapon (mines)
    struct Blast { sf::Vector2f position; float radius; float damage; bool hurtsOwner; };
    struct MeleeHit { sf::Vector2f origin; sf::Vector2f direction; float reach; float arc; float damage; };

    static constexpr float MINE_TRIGGER_RADIUS = 26.f;   // px
    static constexpr float THROW_MIN_DISTANCE = 80.f;    // px
    static constexpr std::size_t MAX_EFFECTS = 900;

    static float meleeDuration(const Weapons::Weapon& weapon);   // seconds, also used by the player animation

    void clear();
    void update(sf::Time dt, Character& prisoner, const Map& map, const Geometry& geometry);
    sf::Vector2f shakeOffset();   // camera shake near explosions

    // Projectiles that touch this circle hit it: they disappear (rockets explode)
    // Returns the damage they do
    float hitCharacter(sf::Vector2f center, float radius);

    // Explodes the armed mines that are under this position
    void triggerMines(sf::Vector2f position);

    // Is there a smoke cloud between these two points?
    [[nodiscard]] bool smokeBetween(sf::Vector2f from, sf::Vector2f to) const;

    [[nodiscard]] const std::vector<Projectile>& projectiles() const { return projectileList; }
    [[nodiscard]] const std::vector<Effect>& effects() const { return effectList; }
    [[nodiscard]] const std::vector<Placed>& placed() const { return placedList; }
    [[nodiscard]] const std::vector<Blast>& blasts() const { return blastList; }          // this frame
    [[nodiscard]] const std::vector<MeleeHit>& meleeHits() const { return meleeList; }    // this frame

private:
    std::vector<Projectile> projectileList;
    std::vector<Effect> effectList;
    std::vector<Placed> placedList;
    std::vector<Blast> blastList;
    std::vector<MeleeHit> meleeList;
    sf::Vector2f playerPosition;
    float shakeAmount = 0.f;
    std::mt19937 rng{std::random_device{}()};

    float uniform(float low, float high);
    Effect makeEffect(EffectKind kind, sf::Vector2f position, float radius, float duration);
    std::size_t countPlaced(Style style) const;

    static float lengthOf(sf::Vector2f v);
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
