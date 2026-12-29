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

    // Canonical form of Coplien
    Character();
    Character(const Character& other);
    Character& operator=(const Character& other);
    ~Character() override;

    explicit Character(sf::Vector2f position);

    void update(sf::Time dt, const Map& map) override;

    void setDirection(sf::Vector2f newDirection);
    void setAimDirection(sf::Vector2f newAimDirection);
    [[nodiscard]] const sf::Vector2f& getAimDirection() const { return m_aimDirection; }
    [[nodiscard]] float getAimDistance() const { return m_aimDistance; }

    // Index in the list of all weapons, -1 for bare hands
    void setWeapon(int index);
    [[nodiscard]] int getWeapon() const { return m_weapon; }
    [[nodiscard]] const Weapons::Weapon* getWeaponType() const;

    void setTrigger(bool held);
    [[nodiscard]] bool isTriggerHeld() const { return m_triggerHeld; }
    [[nodiscard]] bool wantsToFire() const;
    [[nodiscard]] bool canFire() const;
    void onFired();
    void onDetonated(float cooldown);
    void startReload();

    [[nodiscard]] int getAmmo() const { return m_weaponState.ammo; }
    [[nodiscard]] bool isReloading() const { return m_weaponState.reload > 0.f; }
    [[nodiscard]] float getReloadProgress() const;
    [[nodiscard]] float getShotAge() const { return m_shotAge; }
    [[nodiscard]] int getShotCount() const { return m_shotCount; }

    // Distance to the first wall in the aim direction
    [[nodiscard]] float getWallDistance() const { return m_wallDistance; }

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
    [[nodiscard]] bool isRevealed() const { return m_revealTime > 0.f; }
    [[nodiscard]] bool justRevealed() const { return m_revealTime >= REVEAL_DURATION; }
    [[nodiscard]] bool canBeSpotted() const { return m_spotCooldown <= 0.f; }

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

    sf::Vector2f m_direction;
    sf::Vector2f m_aimDirection;
    float m_aimDistance;
    float m_wallDistance;

    int m_weapon;
    Weapons::WeaponState m_weaponState;
    bool m_triggerHeld;
    bool m_triggerPressed;   // pressed but not used by a shot yet
    float m_reloadDuration;
    float m_shotAge;
    int m_shotCount;

    float m_revealTime;
    float m_spotCooldown;
};

#endif // OGNENNYOSTROV_CHARACTER_H
