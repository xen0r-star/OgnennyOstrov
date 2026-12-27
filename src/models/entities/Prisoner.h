#ifndef OGNENNYOSTROV_PRISONER_H
#define OGNENNYOSTROV_PRISONER_H

#include <SFML/System/Vector2.hpp>
#include <SFML/System/Time.hpp>
#include "core/Config.h"
#include "models/map/Tile.h"
#include "models/weapons/Weapons.h"
#include <vector>

class Prisoner {
public:
    explicit Prisoner(sf::Vector2f position);

    void setDirection(sf::Vector2f newDirection);
    void setAimDirection(sf::Vector2f newAimDirection);
    void update(sf::Time dt, const Map& map);
    bool moveToNearestFreeSpot(sf::Vector2f target, const Map& map);
    [[nodiscard]] int getWeapon() const { return weapon; }   // index in Weapons::ALL, -1 = bare hands
    void setWeapon(int w);
    [[nodiscard]] const Weapons::Weapon* getWeaponType() const;   // nullptr = bare hands

    void setTrigger(bool held);
    [[nodiscard]] bool wantsToFire() const;   // held (automatic) or freshly pressed
    [[nodiscard]] bool canFire() const;       // no cooldown, no reload, ammo left
    void onFired();
    void onDetonated(float cooldown);         // C4: no ammo used
    void startReload();

    [[nodiscard]] int getAmmo() const { return weaponState.ammo; }
    [[nodiscard]] bool isReloading() const { return weaponState.reload > 0.f; }
    [[nodiscard]] float getReloadProgress() const;   // 0..1
    [[nodiscard]] float getShotAge() const { return shotAge; }       // seconds since the last attack
    [[nodiscard]] int getShotCount() const { return shotCount; }
    [[nodiscard]] bool isTriggerHeld() const { return triggerHeld; }
    [[nodiscard]] float getAimDistance() const { return aimDistance; }   // player -> mouse (px)

    // Distance (px) to the first wall in the aim direction, WALL_PROBE_LENGTH if none
    [[nodiscard]] float getWallDistance() const { return wallDistance; }

    static constexpr float WALL_PROBE_LENGTH = 260.f;   // longer than the longest weapon

    // Distance (px) to the first obstacle along `direction` (length 1), `maxDistance` if none
    static float castRay(sf::Vector2f origin, sf::Vector2f direction, float maxDistance, const Map& map);

    [[nodiscard]] const sf::Vector2f& getPosition() const;
    [[nodiscard]] const sf::Vector2f& getAimDirection() const;
    [[nodiscard]] bool isHidden(const Map& map) const;

    // Collisions between characters
    static constexpr float getRadius() { return HITBOX_RADIUS; }
    static bool canStandAt(sf::Vector2f pos, const Map& map);
    sf::Vector2f pushBy(sf::Vector2f offset, const Map& map);

    // Health
    static constexpr float MAX_HEALTH = 100.f;
    void takeDamage(float amount);
    [[nodiscard]] float getHealth() const { return health; }
    [[nodiscard]] bool isDead() const { return health <= 0.f; }

    // Position reveal: a revealed prisoner is shown to everyone, even through walls
    void reveal();                                   // shows his position for REVEAL_DURATION
    void spot();                                     // a warden saw him: reveal + SPOT_COOLDOWN without being spotted
    [[nodiscard]] bool isRevealed() const { return revealTime > 0.f; }
    [[nodiscard]] bool justRevealed() const { return revealTime >= REVEAL_DURATION; }   // reveal() vient d'être appelé
    [[nodiscard]] bool canBeSpotted() const { return spotCooldown <= 0.f; }

private:
    static constexpr float HITBOX_RADIUS = 30.f; // 60 px
    static constexpr float WALL_PROBE_SPREAD = 15.f; // px between the 3 wall rays

    void updateWallDistance(const Map& map);
    void updateWeapon(float seconds);

    static sf::Vector2f cellCenter(int cellX, int cellY);
    [[nodiscard]] bool canStandInCell(int cellX, int cellY, const Map& map) const;
    [[nodiscard]] bool canWalkToNeighborCell(int cellX, int cellY, int dx, int dy, const Map& map) const;
    int floodFillCells(int startX, int startY, const Map& map, std::vector<char>& visited) const;

    sf::Vector2f position;
    sf::Vector2f direction{0.f, 0.f};
    sf::Vector2f aimDirection{0.f, 1.f};
    float speed = 400.f;
    int weapon = -1;   // -1 = mains nues
    float wallDistance = WALL_PROBE_LENGTH;

    static constexpr float NO_SHOT_YET = 100.f;   // shotAge when nothing was fired

    Weapons::WeaponState weaponState;
    bool triggerHeld = false;
    bool triggerPressed = false;     // pressed and not used yet
    float reloadDuration = 0.f;
    float shotAge = NO_SHOT_YET;
    int shotCount = 0;
    float aimDistance = 0.f;
    float health = MAX_HEALTH;
    float revealTime = 0.f;     // time left during which his position is shown (s)
    float spotCooldown = 0.f;   // time left before a warden can spot him again (s)
};

#endif // OGNENNYOSTROV_PRISONER_H
