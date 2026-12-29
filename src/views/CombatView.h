#ifndef OGNENNYOSTROV_COMBATVIEW_H
#define OGNENNYOSTROV_COMBATVIEW_H

#include "models/weapons/Combat.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Texture.hpp>

/** Draws the projectiles and the effects of a Combat */

class CombatView {
public:
    CombatView();

    void update(sf::Time dt);

    // Below the characters
    void drawGround(sf::RenderWindow& window, const Combat& combat, const sf::Texture& weaponTexture, float texelScale) const;

    // Above the characters
    void drawAir(sf::RenderWindow& window, const Combat& combat, const sf::Texture& weaponTexture, float texelScale) const;

private:
    float m_time;
    mutable sf::CircleShape m_circle;   // reused for every disc
    mutable sf::RectangleShape m_box;   // reused for every rectangle and line

    static float hash01(unsigned seed, unsigned index);
    static float clamp01(float v);
    static sf::Color rgba(float r, float g, float b, float a);

    void disc(sf::RenderWindow& window, sf::Vector2f position, float radius, sf::Color color) const;
    void ring(sf::RenderWindow& window, sf::Vector2f position, float radius, float thickness, sf::Color color) const;
    void rect(sf::RenderWindow& window, sf::Vector2f center, sf::Vector2f size, float rotation, sf::Color color) const;
    void line(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, float width, sf::Color color) const;
    void drawWeaponSprite(sf::RenderWindow& window, const sf::Texture& texture, float texelScale, int weaponIndex,
                          sf::Vector2f position, float rotation, float scale) const;

    void drawScorch(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawFire(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawPlacedLight(sf::RenderWindow& window, const Combat::Placed& item) const;

    void drawProjectile(sf::RenderWindow& window, const Combat::Projectile& p, const sf::Texture& texture, float texelScale) const;
    void drawExplosion(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawSmokePuff(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawSmoke(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawSpark(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawSlash(sf::RenderWindow& window, const Combat::Effect& e) const;
    void drawBolt(sf::RenderWindow& window, const Combat::Effect& e) const;
};

#endif // OGNENNYOSTROV_COMBATVIEW_H
