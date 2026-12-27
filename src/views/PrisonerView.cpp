#include "PrisonerView.h"
#include "SFML/Graphics/CircleShape.hpp"
#include "SFML/Graphics/Sprite.hpp"
#include "core/Config.h"
#include "models/weapons/Combat.h"
#include "views/Weapons.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
    constexpr int FRAME_SIZE = 270;           // Skin size (player.png)
    constexpr int SKIN_COUNT = 4;             // Number of skins
    constexpr float REFERENCE_SPEED = 400.f;  // Player speed

    constexpr int HAND_SIZE = 108;            // Hand size (player.png)
    constexpr int HAND_SHEET_Y = FRAME_SIZE;  // Hand position in the sprite sheet

    constexpr float SPRITE_SCALE = PLAYER_DRAW_SIZE / FRAME_SIZE;   // player.png -> screen

    constexpr float ATLAS_UNIT = WeaponAtlas::UNIT;

    // Bare hands, same coordinates as the atlas
    constexpr WeaponAtlas::Point BARE_HAND_LEFT  {-12.f, -24.f};
    constexpr WeaponAtlas::Point BARE_HAND_RIGHT { 12.f, -24.f};
    constexpr float BARE_HAND_REACH = -BARE_HAND_RIGHT.y + WeaponAtlas::HAND_DIAMETER / 2.f;
    constexpr float HAND_SWING = 0.f;         // Bare hands swing amplitude while walking (px)

    constexpr float RAISE_SPEED = 20.f;       // How fast the weapon goes up / down

    // The wall ray must reach as far as the longest weapon
    static_assert(WeaponAtlas::longestReach() * ATLAS_UNIT + WeaponAtlas::WALL_TOLERANCE <= Character::WALL_PROBE_LENGTH,
                  "Prisoner::WALL_PROBE_LENGTH is shorter than the longest weapon");

    constexpr float HIDDEN_ALPHA = 110.f;  // Player opacity in a bush (0-255)
    constexpr float HIDE_SPEED   = 10.f;   // Fade speed

    constexpr float PI = 3.14159265f;
    constexpr float RAD_TO_DEG = 180.f / PI;

    constexpr float MUZZLE_FLASH_TIME = 0.06f;   // Seconds
    constexpr float RELEASE_TIME = 0.12f;        // Seconds before a thrown / placed weapon leaves the hands

    using Style = Weapons::AttackStyle;

    // Hands movement during an attack, around the main hand
    struct Motion {
        float angle = 0.f;    // degrees, clockwise (towards the right of the player)
        float thrust = 0.f;   // atlas units, > 0 = forward
        float shake = 0.f;    // atlas units, sideways
    };

    float easeInOut(const float t) { return t * t * (3.f - 2.f * t); }

    bool isThrownOrPlaced(const Style style) {
        return style == Style::Molotov || style == Style::Dynamite || style == Style::Smoke ||
               style == Style::C4 || style == Style::Mine;
    }

    bool hasMuzzleFlash(const Style style) {
        return style == Style::Bullet || style == Style::Pellets || style == Style::Rocket ||
               style == Style::Grenade || style == Style::Taser || style == Style::Flame;
    }

    // nullptr = bare hands (also once a grenade / mine has left the hands)
    const WeaponAtlas::Sprite* visibleWeapon(const Character& prisoner) {
        const Weapons::Weapon* type = prisoner.getWeaponType();
        if (type != nullptr && isThrownOrPlaced(type->style) && prisoner.getAmmo() <= 0 &&
            prisoner.getShotAge() > RELEASE_TIME) {
            return nullptr;
        }
        return WeaponAtlas::find(prisoner.getWeapon());
    }

    Motion motionFor(const Weapons::Weapon& weapon, const Character& prisoner, const float time) {
        Motion motion;
        const float age = prisoner.getShotAge();

        switch (weapon.style) {
            case Style::Swing: {
                const float duration = Combat::meleeDuration(weapon);
                const float half = weapon.arc * 0.5f;
                if (age < duration) {
                    const float u = age / duration;
                    motion.angle = half - weapon.arc * easeInOut(u);
                    motion.thrust = 6.f * std::sin(PI * u);
                } else if (age < duration * 1.7f) {
                    const float u = (age - duration) / (duration * 0.7f);
                    motion.angle = -half * (1.f - easeInOut(u));
                }
                break;
            }
            case Style::Stab: {
                const float duration = Combat::meleeDuration(weapon);
                if (age < duration) {
                    const float u = age / duration;
                    motion.thrust = 20.f * std::sin(PI * u);
                    motion.angle = -6.f * std::sin(PI * u);
                }
                break;
            }
            case Style::Saw:              // shakes while the trigger is held
                if (prisoner.isTriggerHeld()) {
                    motion.shake = 0.8f * std::sin(time * 95.f);
                    motion.angle = 1.6f * std::sin(time * 73.f);
                    motion.thrust = 1.5f;
                }
                break;
            case Style::Molotov:
            case Style::Dynamite:
            case Style::Smoke:            // throwing arm
                if (age < RELEASE_TIME) {
                    const float u = age / RELEASE_TIME;
                    motion.thrust = 12.f * std::sin(PI * u);
                    motion.angle = -20.f * std::sin(PI * u);
                }
                break;
            case Style::C4:
            case Style::Mine:             // puts it down in front
                if (age < RELEASE_TIME) motion.thrust = 10.f * std::sin(PI * age / RELEASE_TIME);
                break;
            default: {                    // firearms: recoil
                const float kickPx = std::clamp(2.f + weapon.damage * 0.12f, 2.f, 14.f);
                const float decay = std::exp(-age * 22.f);
                motion.thrust = -kickPx / ATLAS_UNIT * decay;
                motion.angle = (prisoner.getShotCount() % 2 == 0 ? 1.f : -1.f) * kickPx * 0.25f * decay;

                // Fast automatic weapons shake
                if (weapon.automatic && weapon.fireRate >= 12.f && age < 0.2f) {
                    motion.shake = 0.5f * std::sin(time * 85.f);
                }
                break;
            }
        }
        return motion;
    }

    // Raised pose (wall / reload), then the attack motion
    struct Hold {
        WeaponAtlas::Pose pose{1.f, 0.f, 0.f};
        Motion motion;
        WeaponAtlas::Point pivot{0.f, 0.f};   // main hand, after the pose

        WeaponAtlas::Point apply(const WeaponAtlas::Point p, const bool withMotion = true) const {
            const WeaponAtlas::Point raised = pose.apply(p);
            if (!withMotion) return raised;

            const float c = std::cos(motion.angle / RAD_TO_DEG);
            const float s = std::sin(motion.angle / RAD_TO_DEG);
            const float x = raised.x - pivot.x;
            const float y = raised.y - pivot.y;
            return {pivot.x + x * c - y * s + motion.shake, pivot.y + x * s + y * c - motion.thrust};
        }
    };
}

PrisonerView::PrisonerView(const std::string& texturePath) {
    if (!texture.loadFromFile(texturePath)) {
        std::cerr << "Could not load " << texturePath << std::endl;
    }

    texture.setSmooth(true);
    if (!weaponTexture.loadFromFile("assets/textures/weapons.png")) {
        std::cerr << "Could not load assets/textures/weapons.png" << std::endl;
    } else {
        // 1 if weapons.png is WeaponAtlas::WIDTH px wide, 3 if it is 3 times bigger...
        weaponTexelScale = static_cast<float>(weaponTexture.getSize().x) / WeaponAtlas::WIDTH;

        // Must be a whole number, the same in width and height
        const float scaleY = static_cast<float>(weaponTexture.getSize().y) / WeaponAtlas::HEIGHT;
        if (std::abs(weaponTexelScale - std::round(weaponTexelScale)) > 0.001f ||
            std::abs(weaponTexelScale - scaleY) > 0.001f) {
            std::cerr << "assets/textures/weapons.png is " << weaponTexture.getSize().x << "x" << weaponTexture.getSize().y
                      << ", expected " << WeaponAtlas::WIDTH << "x" << WeaponAtlas::HEIGHT
                      << " multiplied by a whole number (" << WeaponAtlas::COLUMNS << " x " << WeaponAtlas::ROWS
                      << " cells of " << WeaponAtlas::CELL << " px)" << std::endl;
        }
    }
    weaponTexture.setSmooth(true);
}

void PrisonerView::reset(const sf::Vector2f position) {
    lastPosition = position;
    moveAmount = 0.f;
    walkPhase = 0.f;
    raiseAmount = 0.f;
}

void PrisonerView::update(const sf::Time dt, const Character& prisoner, const bool hidden) {
    const float seconds = std::max(dt.asSeconds(), 0.0001f);
    const sf::Vector2f delta = prisoner.getPosition() - lastPosition;
    lastPosition = prisoner.getPosition();

    const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    const float target = std::min(distance / seconds / REFERENCE_SPEED, 1.f);

    moveAmount += (target - moveAmount) * (1.f - std::exp(-14.f * seconds));
    walkPhase += distance * 0.025f;
    idleTime += seconds;
    hideAmount += ((hidden ? 1.f : 0.f) - hideAmount) * (1.f - std::exp(-HIDE_SPEED * seconds));

    // Wall in front: raise the weapon (or the fists) smoothly
    const WeaponAtlas::Sprite* weapon = visibleWeapon(prisoner);
    const float wallDistance = prisoner.getWallDistance();
    const float targetRaise = weapon != nullptr
        ? WeaponAtlas::raiseNeeded(*weapon, wallDistance)
        : WeaponAtlas::raiseNeeded(BARE_HAND_REACH, -BARE_HAND_RIGHT.y, wallDistance);
    raiseAmount += (targetRaise - raiseAmount) * (1.f - std::exp(-RAISE_SPEED * seconds));
}

void PrisonerView::draw(sf::RenderWindow& window, const Character& prisoner, int character) const {
    character = std::clamp(character, 0, SKIN_COUNT - 1);
    const sf::Vector2f pos = prisoner.getPosition();

    const float swing = std::sin(walkPhase) * moveAmount;                      // -1..1
    const float bounce = std::abs(std::sin(walkPhase)) * moveAmount;         //  0..1
    const float breath = std::sin(idleTime * 2.2f) * (1.f - moveAmount);     // Breathing at rest
    const sf::Color tint(255, 255, 255, static_cast<sf::Uint8>(
        255.f + (HIDDEN_ALPHA - 255.f) * hideAmount)
    );

    const sf::Vector2f aim = prisoner.getAimDirection();
    const sf::Vector2f side(-aim.y, aim.x);                                   // right of the player
    const float rotation = std::atan2(aim.y, aim.x) * RAD_TO_DEG + 90.f;     // sprites point up (-y)

    // Weapon and hands follow the body
    const sf::Vector2f center(pos.x, pos.y - bounce * 3.f + breath * 1.5f);

    // Atlas coordinates -> world position
    const auto toWorld = [&](const WeaponAtlas::Point p) {
        return center + side * (p.x * ATLAS_UNIT) - aim * (p.y * ATLAS_UNIT);
    };

    const Weapons::Weapon* type = prisoner.getWeaponType();
    const WeaponAtlas::Sprite* weapon = visibleWeapon(prisoner);

    // Reloading: the weapon comes down and tilts, then goes back
    const float reloadAmount = prisoner.isReloading() ? std::sin(PI * prisoner.getReloadProgress()) : 0.f;
    const float raise = std::max(raiseAmount, 0.55f * reloadAmount);

    Hold hold;
    hold.pose = WeaponAtlas::poseFor(weapon != nullptr ? -weapon->handRight.y : -BARE_HAND_RIGHT.y, raise);
    hold.pivot = hold.pose.apply(weapon != nullptr ? weapon->handRight : BARE_HAND_RIGHT);
    if (weapon != nullptr && type != nullptr) {
        hold.motion = motionFor(*type, prisoner, idleTime);
        hold.motion.angle += 22.f * reloadAmount;
    }

    // 1. Weapon (under the body)
    if (weapon != nullptr) {
        drawWeapon(window, *weapon, toWorld(hold.apply(weapon->offset)), rotation + hold.motion.angle,
                   hold.pose.scale, tint);

        // Muzzle flash
        const float age = prisoner.getShotAge();
        if (type != nullptr && hasMuzzleFlash(type->style) && age < MUZZLE_FLASH_TIME && raise < 0.5f) {
            const sf::Vector2f muzzle = toWorld(hold.apply({weapon->offset.x, -WeaponAtlas::reach(*weapon)}));
            const float fade = 1.f - age / MUZZLE_FLASH_TIME;
            const float size = std::clamp(5.f + type->damage * 0.07f + (type->pellets > 1 ? 4.f : 0.f), 5.f, 15.f)
                               * (0.7f + 0.3f * fade);
            const float turn = static_cast<float>(prisoner.getShotCount() * 47 % 360);

            sf::CircleShape flash(size, 6);
            flash.setOrigin(size, size);
            flash.setPosition(muzzle);
            flash.setRotation(turn);
            flash.setFillColor(sf::Color(255, 170, 50, static_cast<sf::Uint8>(230.f * fade)));
            window.draw(flash);

            sf::CircleShape core(size * 0.5f, 5);
            core.setOrigin(size * 0.5f, size * 0.5f);
            core.setPosition(muzzle);
            core.setRotation(-turn);
            core.setFillColor(sf::Color(255, 245, 190, static_cast<sf::Uint8>(255.f * fade)));
            window.draw(core);
        }
    }

    // 2. Body
    if (texture.getSize().x >= static_cast<unsigned>(FRAME_SIZE * (character + 1))) {
        sf::Sprite body(texture, sf::IntRect(character * FRAME_SIZE, 0, FRAME_SIZE, FRAME_SIZE));
        body.setOrigin(FRAME_SIZE / 2.f, FRAME_SIZE / 2.f);
        body.setColor(tint);

        body.setScale(SPRITE_SCALE * (1.f + 0.015f * breath), SPRITE_SCALE * (1.f - 0.015f * breath));
        body.setPosition(pos.x, pos.y - bounce * 3.f);
        window.draw(body);
    }

    // 3. Hands (over the body and the weapon)
    if (texture.getSize().x >= static_cast<unsigned>(HAND_SIZE * (character + 1)) &&
        texture.getSize().y >= static_cast<unsigned>(HAND_SHEET_Y + HAND_SIZE)) {
        sf::Sprite hand(texture, sf::IntRect(character * HAND_SIZE, HAND_SHEET_Y, HAND_SIZE, HAND_SIZE));
        hand.setOrigin(HAND_SIZE / 2.f, HAND_SIZE / 2.f);
        hand.setScale(SPRITE_SCALE, SPRITE_SCALE);
        hand.setColor(tint);
        hand.setRotation(rotation - 180.f);   // the hand sprite faces the other way

        // The left hand follows only if the weapon needs two hands
        const bool twoHands = weapon != nullptr && weapon->hands == 2;
        sf::Vector2f leftHand  = toWorld(hold.apply(weapon != nullptr ? weapon->handLeft  : BARE_HAND_LEFT, twoHands));
        sf::Vector2f rightHand = toWorld(hold.apply(weapon != nullptr ? weapon->handRight : BARE_HAND_RIGHT));

        if (weapon == nullptr) {   // bare hands swing while walking
            leftHand  += aim * (swing * HAND_SWING);
            rightHand -= aim * (swing * HAND_SWING);
        }

        hand.setPosition(leftHand);
        window.draw(hand);
        hand.setPosition(rightHand);
        window.draw(hand);
    }
}

void PrisonerView::drawWeapon(sf::RenderWindow& window, const WeaponAtlas::Sprite& weapon,
                              const sf::Vector2f position, const float rotation, const float lengthScale,
                              const sf::Color tint) const {
    if (weaponTexelScale <= 0.f) return;   // weapons.png not loaded

    // Cell of the weapon in weapons.png (in pixels of the image)
    const int cell = static_cast<int>(std::lround(WeaponAtlas::CELL * weaponTexelScale));

    sf::Sprite sprite(weaponTexture, sf::IntRect(weapon.col * cell, weapon.row * cell, cell, cell));
    sprite.setOrigin(cell / 2.f, cell / 2.f);
    // Only the length shrinks when raised
    sprite.setScale(ATLAS_UNIT / weaponTexelScale, ATLAS_UNIT / weaponTexelScale * lengthScale);
    sprite.setRotation(rotation);
    sprite.setColor(tint);
    sprite.setPosition(position);
    window.draw(sprite);
}
