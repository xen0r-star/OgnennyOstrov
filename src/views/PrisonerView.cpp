#include "views/PrisonerView.h"

#include "core/Config.h"
#include "models/weapons/Combat.h"
#include "utils/Geometry.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
    constexpr int FRAME_SIZE = 270;   // one skin in player.png
    constexpr float REFERENCE_SPEED = 400.f;

    constexpr int HAND_SIZE = 108;   // one hand in player.png
    constexpr int HAND_SHEET_Y = FRAME_SIZE;   // the hands are below the skins

    constexpr float SPRITE_SCALE = PLAYER_DRAW_SIZE / FRAME_SIZE;

    constexpr float ATLAS_UNIT = WeaponAtlas::UNIT;

    // Same coordinates as the atlas
    constexpr WeaponAtlas::Point BARE_HAND_LEFT  {-12.f, -24.f};
    constexpr WeaponAtlas::Point BARE_HAND_RIGHT { 12.f, -24.f};
    constexpr float BARE_HAND_REACH = -BARE_HAND_RIGHT.y + WeaponAtlas::HAND_DIAMETER / 2.f;
    constexpr float HAND_SWING = 0.f;

    constexpr float RAISE_SPEED = 20.f;

    constexpr float HIDDEN_ALPHA = 110.f;   // out of 255
    constexpr float HIDE_SPEED   = 10.f;

    constexpr float MUZZLE_FLASH_TIME = 0.06f;
    constexpr float RELEASE_TIME = 0.12f;   // time before a thrown weapon leaves the hands

    using Style = Weapons::AttackStyle;

    // Move of the hands during an attack, around the main hand
    struct Motion {
        float angle = 0.f;   // clockwise degrees
        float thrust = 0.f;   // forward, in atlas units
        float shake = 0.f;   // sideways, in atlas units
    };

    float easeInOut(const float t) {
        return t * t * (3.f - 2.f * t);
    }

    bool isThrownOrPlaced(const Style style) {
        return style == Style::Molotov || style == Style::Dynamite || style == Style::Smoke ||
               style == Style::C4 || style == Style::Mine;
    }

    bool hasMuzzleFlash(const Style style) {
        return style == Style::Bullet || style == Style::Pellets || style == Style::Rocket ||
               style == Style::Grenade || style == Style::Taser || style == Style::Flame;
    }

    // Bare hands too when a grenade or a mine has just left the hands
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
            case Style::Saw:   // shakes while the trigger is held
                if (prisoner.isTriggerHeld()) {
                    motion.shake = 0.8f * std::sin(time * 95.f);
                    motion.angle = 1.6f * std::sin(time * 73.f);
                    motion.thrust = 1.5f;
                }
                break;
            case Style::Molotov:
            case Style::Dynamite:
            case Style::Smoke:   // throw
                if (age < RELEASE_TIME) {
                    const float u = age / RELEASE_TIME;
                    motion.thrust = 12.f * std::sin(PI * u);
                    motion.angle = -20.f * std::sin(PI * u);
                }
                break;
            case Style::C4:
            case Style::Mine:   // puts it on the ground
                if (age < RELEASE_TIME) motion.thrust = 10.f * std::sin(PI * age / RELEASE_TIME);
                break;
            default: {   // recoil of the guns
                const float kickPx = std::clamp(2.f + weapon.damage * 0.12f, 2.f, 14.f);
                const float decay = std::exp(-age * 22.f);
                motion.thrust = -kickPx / ATLAS_UNIT * decay;
                motion.angle = (prisoner.getShotCount() % 2 == 0 ? 1.f : -1.f) * kickPx * 0.25f * decay;

                if (weapon.automatic && weapon.fireRate >= 12.f && age < 0.2f) {
                    motion.shake = 0.5f * std::sin(time * 85.f);
                }
                break;
            }
        }
        return motion;
    }

    // Raised pose in front of a wall or for a reload, then the move of the attack
    struct Hold {
        WeaponAtlas::Pose pose{1.f, 0.f, 0.f};
        Motion motion;
        WeaponAtlas::Point pivot{0.f, 0.f};   // main hand after the pose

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

PrisonerView::PrisonerView(const std::string& texturePath)
    : m_weaponTexelScale(0.f),
      m_lastPosition(0.f, 0.f),
      m_moveAmount(0.f),
      m_walkPhase(0.f),
      m_idleTime(0.f),
      m_hideAmount(0.f),
      m_raiseAmount(0.f) {
    if (!m_texture.loadFromFile(texturePath)) {
        std::cerr << "Could not load " << texturePath << std::endl;
    }

    m_texture.setSmooth(true);
    if (!m_weaponTexture.loadFromFile("assets/textures/weapons.png")) {
        std::cerr << "Could not load assets/textures/weapons.png" << std::endl;
    } else {
        // The image can be bigger than the atlas, but only by a whole number
        m_weaponTexelScale = static_cast<float>(m_weaponTexture.getSize().x) / WeaponAtlas::WIDTH;

        const float scaleY = static_cast<float>(m_weaponTexture.getSize().y) / WeaponAtlas::HEIGHT;
        if (std::abs(m_weaponTexelScale - std::round(m_weaponTexelScale)) > 0.001f ||
            std::abs(m_weaponTexelScale - scaleY) > 0.001f) {
            std::cerr << "assets/textures/weapons.png is " << m_weaponTexture.getSize().x << "x" << m_weaponTexture.getSize().y
                      << ", expected " << WeaponAtlas::WIDTH << "x" << WeaponAtlas::HEIGHT
                      << " multiplied by a whole number (" << WeaponAtlas::COLUMNS << " x " << WeaponAtlas::ROWS
                      << " cells of " << WeaponAtlas::CELL << " px)" << std::endl;
        }
    }
    m_weaponTexture.setSmooth(true);
}

void PrisonerView::reset(const sf::Vector2f position) {
    m_lastPosition = position;
    m_moveAmount = 0.f;
    m_walkPhase = 0.f;
    m_raiseAmount = 0.f;
}

void PrisonerView::update(const sf::Time dt, const Character& prisoner, const bool hidden) {
    const float seconds = std::max(dt.asSeconds(), 0.0001f);
    const sf::Vector2f delta = prisoner.getPosition() - m_lastPosition;
    m_lastPosition = prisoner.getPosition();

    const float distance = length(delta);
    const float target = std::min(distance / seconds / REFERENCE_SPEED, 1.f);

    m_moveAmount += (target - m_moveAmount) * (1.f - std::exp(-14.f * seconds));
    m_walkPhase += distance * 0.025f;
    m_idleTime += seconds;
    m_hideAmount += ((hidden ? 1.f : 0.f) - m_hideAmount) * (1.f - std::exp(-HIDE_SPEED * seconds));

    // Raises the weapon smoothly in front of a wall
    const WeaponAtlas::Sprite* weapon = visibleWeapon(prisoner);
    const float wallDistance = prisoner.getWallDistance();
    const float targetRaise = weapon != nullptr
        ? WeaponAtlas::raiseNeeded(*weapon, wallDistance)
        : WeaponAtlas::raiseNeeded(BARE_HAND_REACH, -BARE_HAND_RIGHT.y, wallDistance);
    m_raiseAmount += (targetRaise - m_raiseAmount) * (1.f - std::exp(-RAISE_SPEED * seconds));
}

void PrisonerView::draw(sf::RenderWindow& window, const Character& prisoner, int skin) const {
    skin = std::clamp(skin, 0, SKIN_COUNT - 1);
    const sf::Vector2f pos = prisoner.getPosition();

    const float swing = std::sin(m_walkPhase) * m_moveAmount;
    const float bounce = std::abs(std::sin(m_walkPhase)) * m_moveAmount;
    const float breath = std::sin(m_idleTime * 2.2f) * (1.f - m_moveAmount);
    const sf::Color tint(255, 255, 255, static_cast<sf::Uint8>(
        255.f + (HIDDEN_ALPHA - 255.f) * m_hideAmount)
    );

    const sf::Vector2f aim = prisoner.getAimDirection();
    const sf::Vector2f side(-aim.y, aim.x);
    const float rotation = std::atan2(aim.y, aim.x) * RAD_TO_DEG + 90.f;   // the sprites look up

    const sf::Vector2f center(pos.x, pos.y - bounce * 3.f + breath * 1.5f);

    // From the atlas to the world
    const auto toWorld = [&](const WeaponAtlas::Point p) {
        return center + side * (p.x * ATLAS_UNIT) - aim * (p.y * ATLAS_UNIT);
    };

    const Weapons::Weapon* type = prisoner.getWeaponType();
    const WeaponAtlas::Sprite* weapon = visibleWeapon(prisoner);

    // During a reload the weapon goes down, tilts and comes back
    const float reloadAmount = prisoner.isReloading() ? std::sin(PI * prisoner.getReloadProgress()) : 0.f;
    const float raise = std::max(m_raiseAmount, 0.55f * reloadAmount);

    Hold hold;
    hold.pose = WeaponAtlas::poseFor(weapon != nullptr ? -weapon->handRight.y : -BARE_HAND_RIGHT.y, raise);
    hold.pivot = hold.pose.apply(weapon != nullptr ? weapon->handRight : BARE_HAND_RIGHT);
    if (weapon != nullptr && type != nullptr) {
        hold.motion = motionFor(*type, prisoner, m_idleTime);
        hold.motion.angle += 22.f * reloadAmount;
    }

    if (weapon != nullptr) {
        drawWeapon(window, *weapon, toWorld(hold.apply(weapon->offset)), rotation + hold.motion.angle,
                   hold.pose.scale, tint);

        const float age = prisoner.getShotAge();
        if (type != nullptr && hasMuzzleFlash(type->style) && age < MUZZLE_FLASH_TIME && raise < 0.5f) {
            const sf::Vector2f muzzle = toWorld(hold.apply({weapon->offset.x, -WeaponAtlas::reach(*weapon)}));
            drawMuzzleFlash(window, *type, prisoner, muzzle);
        }
    }

    if (m_texture.getSize().x >= static_cast<unsigned>(FRAME_SIZE * (skin + 1))) {
        sf::Sprite body(m_texture, sf::IntRect(skin * FRAME_SIZE, 0, FRAME_SIZE, FRAME_SIZE));
        body.setOrigin(FRAME_SIZE / 2.f, FRAME_SIZE / 2.f);
        body.setColor(tint);

        body.setScale(SPRITE_SCALE * (1.f + 0.015f * breath), SPRITE_SCALE * (1.f - 0.015f * breath));
        body.setPosition(pos.x, pos.y - bounce * 3.f);
        window.draw(body);
    }

    if (m_texture.getSize().x >= static_cast<unsigned>(HAND_SIZE * (skin + 1)) &&
        m_texture.getSize().y >= static_cast<unsigned>(HAND_SHEET_Y + HAND_SIZE)) {
        sf::Sprite hand(m_texture, sf::IntRect(skin * HAND_SIZE, HAND_SHEET_Y, HAND_SIZE, HAND_SIZE));
        hand.setOrigin(HAND_SIZE / 2.f, HAND_SIZE / 2.f);
        hand.setScale(SPRITE_SCALE, SPRITE_SCALE);
        hand.setColor(tint);
        hand.setRotation(rotation - 180.f);   // the hand looks the other way in the image

        // The left hand only follows the weapon if it needs two hands
        const bool twoHands = weapon != nullptr && weapon->hands == 2;
        sf::Vector2f leftHand  = toWorld(hold.apply(weapon != nullptr ? weapon->handLeft  : BARE_HAND_LEFT, twoHands));
        sf::Vector2f rightHand = toWorld(hold.apply(weapon != nullptr ? weapon->handRight : BARE_HAND_RIGHT));

        if (weapon == nullptr) {
            leftHand  += aim * (swing * HAND_SWING);
            rightHand -= aim * (swing * HAND_SWING);
        }

        hand.setPosition(leftHand);
        window.draw(hand);
        hand.setPosition(rightHand);
        window.draw(hand);
    }
}

void PrisonerView::drawMuzzleFlash(sf::RenderWindow& window, const Weapons::Weapon& weapon, const Character& prisoner,
                                   const sf::Vector2f muzzle) {
    const float fade = 1.f - prisoner.getShotAge() / MUZZLE_FLASH_TIME;
    const float baseSize = 5.f + weapon.damage * 0.07f + (weapon.pellets > 1 ? 4.f : 0.f);
    const float size = std::clamp(baseSize, 5.f, 15.f) * (0.7f + 0.3f * fade);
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

void PrisonerView::drawWeapon(sf::RenderWindow& window, const WeaponAtlas::Sprite& weapon,
                              const sf::Vector2f position, const float rotation, const float lengthScale,
                              const sf::Color tint) const {
    if (m_weaponTexelScale <= 0.f) return;

    const int cell = static_cast<int>(std::lround(WeaponAtlas::CELL * m_weaponTexelScale));

    sf::Sprite sprite(m_weaponTexture, sf::IntRect(weapon.col * cell, weapon.row * cell, cell, cell));
    sprite.setOrigin(cell / 2.f, cell / 2.f);
    // Only the length changes when the weapon is raised
    sprite.setScale(ATLAS_UNIT / m_weaponTexelScale, ATLAS_UNIT / m_weaponTexelScale * lengthScale);
    sprite.setRotation(rotation);
    sprite.setColor(tint);
    sprite.setPosition(position);
    window.draw(sprite);
}
