#ifndef OGNENNYOSTROV_PRISONERVIEW_H
#define OGNENNYOSTROV_PRISONERVIEW_H

#include "models/entities/Prisoner.h"
#include "SFML/Graphics/RenderWindow.hpp"
#include "SFML/Graphics/Texture.hpp"
#include <string>

namespace WeaponAtlas { struct Sprite; }

namespace WeaponAtlas { struct Sprite; }

class PrisonerView {
public:
    explicit PrisonerView(const std::string& texturePath = "assets/textures/player.png");

    void reset(sf::Vector2f position);
    void update(sf::Time dt, const Prisoner& prisoner, bool hidden);
    void draw(sf::RenderWindow& window, const Prisoner& prisoner, int character) const;

    [[nodiscard]] const sf::Texture& getWeaponTexture() const { return weaponTexture; }
    [[nodiscard]] float getWeaponTexelScale() const { return weaponTexelScale; }

private:
    sf::Texture texture; // assets/textures/player.png
    sf::Texture weaponTexture; // assets/textures/weapons.png
    float weaponTexelScale = 0.f; // pixels of weapons.png per atlas unit

    void drawWeapon(sf::RenderWindow& window, const WeaponAtlas::Sprite& weapon, sf::Vector2f position,
                    float rotation, float lengthScale, sf::Color tint) const;

    sf::Vector2f lastPosition{0.f, 0.f};
    float moveAmount = 0.f;
    float walkPhase = 0.f;
    float idleTime = 0.f;
    float hideAmount = 0.f;
    float raiseAmount = 0.f;   // 0 = weapon held out, 1 = raised against the body
};


#endif //OGNENNYOSTROV_PRISONERVIEW_H
