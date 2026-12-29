#ifndef OGNENNYOSTROV_CHARACTER_H
#define OGNENNYOSTROV_CHARACTER_H

#include "core/Config.h"
#include "models/entities/Entity.h"
#include "models/map/Tile.h"
#include "models/weapons/Weapons.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <vector>

/** Body shared by the player, the bots and the guardians */

class Character : public Entity {
public:
    static constexpr float MAX_HEALTH = 100.f;

    // Has to be longer than the longest weapon
    static constexpr float WALL_PROBE_LENGTH = 260.f;

    void update(sf::Time dt, const Map& map) override;

    void setDirection(sf::Vector2f newDirection);
    void setAimDirection(sf::Vector2f newAimDirection);
    [[nodiscard]] const sf::Vector2f& getAimDirection() const { return aimDirection; }
    [[nodiscard]] float getAimDistance() const { return aimDistance; }

    // Index in the list of all weapons, -1 for bare hands
    void setWeapon(int index);
    [[nodiscard]] int getWeapon() const { return weapon; }
    [[nodiscard]] const Weapons::Weapon* getWeaponType() const;

    void setTrigger(bool held);
    [[nodiscard]] bool isTriggerHeld() const { return triggerHeld; }
    [[nodiscard]] bool wantsToFire() const;
    [[nodiscard]] bool canFire() const;
    void onFired();
    void onDetonated(float cooldown);
    void startReload();

    [[nodiscard]] int getAmmo() const { return weaponState.ammo; }
    [[nodiscard]] bool isReloading() const { return weaponState.reload > 0.f; }
    [[nodiscard]] float getReloadProgress() const;
    [[nodiscard]] float getShotAge() const { return shotAge; }
    [[nodiscard]] int getShotCount() const { return shotCount; }

    // Distance to the first wall in the aim direction
    [[nodiscard]] float getWallDistance() const { return wallDistance; }

    // Distance to the first wall, or maxDistance if there is none
    static float castRay(sf::Vector2f origin, sf::Vector2f direction, float maxDistance, const Map& map);

    static constexpr float getRadius() { return HITBOX_RADIUS; }
    static bool canStandAt(sf::Vector2f pos, const Map& map);
    [[nodiscard]] bool isHidden(const Map& map) const;

    // Returns the move that was really done, walls can block a part of it
    sf::Vector2f pushBy(sf::Vector2f offset, const Map& map);
    bool moveToNearestFreeSpot(sf::Vector2f target, const Map& map);

    void reveal();
    void spot();
    [[nodiscard]] bool isRevealed() const { return revealTime > 0.f; }
    [[nodiscard]] bool justRevealed() const { return revealTime >= REVEAL_DURATION; }
    [[nodiscard]] bool canBeSpotted() const { return spotCooldown <= 0.f; }

private:
    static constexpr float HITBOX_RADIUS = 30.f;
    static constexpr float WALL_PROBE_SPREAD = 15.f;
    static constexpr float NO_SHOT_YET = 100.f;

    void updateWallDistance(const Map& map);
    void updateWeapon(float seconds);

    static sf::Vector2f cellCenter(int cellX, int cellY);
    [[nodiscard]] bool canStandInCell(int cellX, int cellY, const Map& map) const;
    [[nodiscard]] bool canWalkToNeighborCell(int cellX, int cellY, int dx, int dy, const Map& map) const;
    int floodFillCells(int startX, int startY, const Map& map, std::vector<char>& visited) const;

    sf::Vector2f direction{0.f, 0.f};
    sf::Vector2f aimDirection{0.f, 1.f};
    float aimDistance = 0.f;
    float wallDistance = WALL_PROBE_LENGTH;

    int weapon = -1;
    Weapons::WeaponState weaponState;
    bool triggerHeld = false;
    bool triggerPressed = false;   // pressed but not used by a shot yet
    float reloadDuration = 0.f;
    float shotAge = NO_SHOT_YET;
    int shotCount = 0;

    float revealTime = 0.f;
    float spotCooldown = 0.f;
};

#endif // OGNENNYOSTROV_CHARACTER_H
