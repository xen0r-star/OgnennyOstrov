#include "models/weapons/WeaponAtlas.h"

#include "models/entities/Character.h"
#include <array>
#include <cstddef>

/** Table of the weapon sprites, the static asserts catch a mistake in it when compiling */

namespace {
    using WeaponAtlas::Sprite;

    // Has to stay in the same order as the list of all weapons
    constexpr std::array<Sprite, 27> SPRITES = {{
        { &Weapons::ASSAULT_RIFLE,     2, 2, 2,  88.0f, { 9.57f, -32.86f }, { 8.0f, -24.0f }, { 6.57f, -46.86f } },
        { &Weapons::BAT,               3, 0, 2,  80.0f, { 8.0f, -44.36f }, { 8.0f, -20.0f }, { 8.0f, -29.9f } },
        { &Weapons::C4,                3, 1, 1,  36.0f, { 8.0f, -35.25f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::CHAINSAW,          1, 2, 2,  65.0f, { 8.0f, -46.0f }, { 8.0f, -20.0f }, { 8.0f, -35.95f } },
        { &Weapons::COMBAT_KNIFE,      1, 0, 1,  46.0f, { 8.0f, -35.43f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::CROWBAR,           6, 0, 2,  55.0f, { 8.0f, -39.39f }, { 8.0f, -18.0f }, { 8.0f, -34.3f } },
        { &Weapons::DOUBLE_BARREL,     1, 3, 2,  90.0f, { 8.0f, -42.19f }, { 8.0f, -24.0f }, { 4.17f, -60.38f } },
        { &Weapons::DYNAMITE,          1, 1, 1,  40.0f, { 8.0f, -36.78f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::FLAMETHROWER,      2, 3, 2,  85.0f, { 0.0f, -28.09f }, { 0.0f, -24.0f }, { 0.0f, -49.34f } },
        { &Weapons::GRENADE_LAUNCHER,  3, 3, 2,  70.0f, { 8.0f, -39.19f }, { 8.0f, -24.0f }, { 6.68f, -54.38f } },
        { &Weapons::HAMMER,            4, 0, 1,  50.0f, { 7.75f, -42.0f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::KNIFE,             0, 0, 1,  40.0f, { 8.0f, -33.14f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::LMG,               4, 2, 2,  95.0f, { 12.24f, -30.37f }, { 8.0f, -24.0f }, { 6.37f, -46.85f } },
        { &Weapons::MACHETE,           2, 0, 1,  62.0f, { 10.12f, -41.3f }, { 9.06f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::MINE,              0, 1, 2,  36.0f, { 0.0f, -38.16f }, { 11.7f, -24.0f }, { -11.7f, -24.0f } },
        { &Weapons::MINIGUN,           5, 3, 2,  80.0f, { 0.0f, -32.89f }, { 12.3f, -24.0f }, { -12.3f, -24.0f } },
        { &Weapons::MOLOTOV,           2, 1, 1,  50.0f, { 8.0f, -44.69f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::PISTOL,            6, 1, 2,  40.0f, { 8.0f, -37.71f }, { 8.0f, -24.0f }, { 1.14f, -30.29f } },
        { &Weapons::REVOLVER,          0, 2, 2,  42.0f, { 8.0f, -39.34f }, { 8.0f, -24.0f }, { 2.34f, -29.66f } },
        { &Weapons::ROCKET_LAUNCHER,   4, 3, 2,  95.0f, { 3.48f, -30.05f }, { 12.46f, -24.0f }, { -4.98f, -30.05f } },
        { &Weapons::SHOTGUN,           0, 3, 2,  92.0f, { 8.0f, -37.43f }, { 8.0f, -24.0f }, { 6.37f, -48.42f } },
        { &Weapons::SHOVEL,            5, 0, 2,  90.0f, { 8.0f, -44.23f }, { 8.0f, -20.0f }, { 8.0f, -42.03f } },
        { &Weapons::SMG,               3, 2, 2,  62.0f, { 9.82f, -28.17f }, { 8.0f, -24.0f }, { 6.7f, -43.54f } },
        { &Weapons::SMOKE_GRENADE,     4, 1, 1,  32.0f, { 7.63f, -33.6f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::SNIPER,            6, 2, 2, 105.0f, { 15.56f, -49.21f }, { 8.0f, -24.0f }, { 6.27f, -56.81f } },
        { &Weapons::TASER,             5, 1, 1,  32.0f, { 8.0f, -35.79f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },
        { &Weapons::TOMMY_GUN,         5, 2, 2,  80.0f, { 12.96f, -42.54f }, { 8.0f, -24.0f }, { -0.13f, -37.82f } },
    }};

    constexpr bool hasSameOrderAsWeapons() {
        if (SPRITES.size() != Weapons::ALL.size()) return false;

        for (std::size_t i = 0; i < SPRITES.size(); ++i) {
            if (SPRITES[i].weapon != Weapons::ALL[i]) return false;
        }
        return true;
    }

    // The hand can be further than the tip of a small weapon
    constexpr float reachOf(const Sprite& sprite) {
        const float tip = -sprite.offset.y + sprite.length / 2.f;
        const float hand = -sprite.handRight.y + WeaponAtlas::HAND_DIAMETER / 2.f;
        return tip > hand ? tip : hand;
    }

    constexpr float longestReach() {
        float longest = 0.f;
        for (const Sprite& sprite : SPRITES) {
            if (reachOf(sprite) > longest) longest = reachOf(sprite);
        }
        return longest;
    }

    static_assert(hasSameOrderAsWeapons(), "SPRITES must be in the same order as Weapons::ALL");
    static_assert(longestReach() * WeaponAtlas::UNIT + WeaponAtlas::WALL_TOLERANCE <= Character::WALL_PROBE_LENGTH,
                  "Character::WALL_PROBE_LENGTH is shorter than the longest weapon");
}

namespace WeaponAtlas {
    Point Pose::apply(const Point point) const {
        return {point.x, -(gripTo + (-point.y - gripFrom) * scale)};
    }

    const Sprite* find(const int weapon) {
        if (weapon < 0 || static_cast<std::size_t>(weapon) >= SPRITES.size()) return nullptr;
        return &SPRITES[weapon];
    }

    float reach(const Sprite& sprite) {
        return reachOf(sprite);
    }

    float raiseNeeded(const float reachForward, const float gripForward, const float wallDistance) {
        const float freeLength = (wallDistance + WALL_TOLERANCE) / UNIT;
        if (freeLength >= reachForward) return 0.f;

        const float fullyRaised = RAISED_GRIP + RAISED_SCALE * (reachForward - gripForward);
        if (reachForward <= fullyRaised) return 0.f;

        const float raise = (reachForward - freeLength) / (reachForward - fullyRaised);
        return raise > 1.f ? 1.f : raise;
    }

    float raiseNeeded(const Sprite& sprite, const float wallDistance) {
        return raiseNeeded(reach(sprite), -sprite.handRight.y, wallDistance);
    }

    bool isBlocked(const Sprite& sprite, const float wallDistance) {
        return raiseNeeded(sprite, wallDistance) >= BLOCK_RAISE;
    }

    Pose poseFor(const float gripForward, const float raise) {
        return {
            1.f + (RAISED_SCALE - 1.f) * raise,
            gripForward,
            gripForward + (RAISED_GRIP - gripForward) * raise
        };
    }
}
