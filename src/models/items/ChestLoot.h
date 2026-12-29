#ifndef OGNENNYOSTROV_CHESTLOOT_H
#define OGNENNYOSTROV_CHESTLOOT_H

#include "models/weapons/Weapons.h"
#include <array>

/** Weapons that a chest can give, sorted by tier */

namespace Weapons {
    // 0 is common, 1 is rare, 2 is epic
    inline constexpr int TIER_COUNT = 3;
    inline constexpr int WEAPONS_PER_TIER = 9;

    inline constexpr std::array<std::array<const Weapon*, WEAPONS_PER_TIER>, TIER_COUNT> TIER_WEAPONS = {{
        {{
            &KNIFE, &COMBAT_KNIFE, &BAT,
            &CROWBAR, &SHOVEL, &HAMMER,
            &PISTOL, &TASER, &SMOKE_GRENADE
        }},
        {{
            &MACHETE, &CHAINSAW, &REVOLVER,
            &SMG, &SHOTGUN, &MOLOTOV,
            &DYNAMITE, &MINE, &TOMMY_GUN
        }},
        {{
            &ASSAULT_RIFLE, &SNIPER, &DOUBLE_BARREL,
            &LMG, &MINIGUN, &FLAMETHROWER,
            &GRENADE_LAUNCHER, &ROCKET_LAUNCHER, &C4
        }},
    }};
}

#endif // OGNENNYOSTROV_CHESTLOOT_H
