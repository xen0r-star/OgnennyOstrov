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

    [[nodiscard]] const sf::Texture& getWeaponTexture() const { return m_weaponTexture; }
    [[nodiscard]] float getWeaponTexelScale() const { return m_weaponTexelScale; }

private:
    sf::Texture m_texture;
    sf::Texture m_weaponTexture;
    float m_weaponTexelScale;   // pixels of weapons.png per atlas unit

    static void drawMuzzleFlash(sf::RenderWindow& window, const Weapons::Weapon& weapon, const Character& prisoner,
                                sf::Vector2f muzzle);
    void drawWeapon(sf::RenderWindow& window, const WeaponAtlas::Sprite& weapon, sf::Vector2f position,
                    float rotation, float lengthScale, sf::Color tint) const;

    sf::Vector2f m_lastPosition;
    float m_moveAmount;
    float m_walkPhase;
    float m_idleTime;
    float m_hideAmount;
    float m_raiseAmount;   // 0 when the weapon is held out, 1 when it is against the body
};

#endif
