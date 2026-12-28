#ifndef OGNENNYOSTROV_PRISONERVIEW_H
#define OGNENNYOSTROV_PRISONERVIEW_H

#include "models/entities/Character.h"
#include "models/weapons/WeaponAtlas.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <string>

/** Draws a character with his hands and his weapon, and animates him */

class PrisonerView {
public:
    static constexpr int SKIN_COUNT = 4;

    explicit PrisonerView(const std::string& texturePath = "assets/textures/player.png");

    void reset(sf::Vector2f position);
    void update(sf::Time dt, const Character& prisoner, bool hidden);
    void draw(sf::RenderWindow& window, const Character& prisoner, int skin) const;

    [[nodiscard]] const sf::Texture& getWeaponTexture() const { return weaponTexture; }
    [[nodiscard]] float getWeaponTexelScale() const { return weaponTexelScale; }

private:
    sf::Texture texture;
    sf::Texture weaponTexture;
    float weaponTexelScale = 0.f;   // pixels of weapons.png per atlas unit

    static void drawMuzzleFlash(sf::RenderWindow& window, const Weapons::Weapon& weapon, const Character& prisoner,
                                sf::Vector2f muzzle);
    void drawWeapon(sf::RenderWindow& window, const WeaponAtlas::Sprite& weapon, sf::Vector2f position,
                    float rotation, float lengthScale, sf::Color tint) const;

    sf::Vector2f lastPosition{0.f, 0.f};
    float moveAmount = 0.f;
    float walkPhase = 0.f;
    float idleTime = 0.f;
    float hideAmount = 0.f;
    float raiseAmount = 0.f;   // 0 when the weapon is held out, 1 when it is against the body
};

#endif
