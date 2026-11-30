//
// Created by amine on 29/11/2026.
//

#ifndef OGNENNYOSTROV_WEAPON_H
#define OGNENNYOSTROV_WEAPON_H

namespace Weapons {
    enum Id {
        DAGGER, SHORT_SWORD, LONG_SWORD, SHORT_SPEAR, SPEAR, CROSSBOW, BOW, ARROW,
        SMALL_DOUBLE_AXE, DOUBLE_AXE, BATTLE_AXE, AXE, HAMMER, MACE, SHIELD, SHIELD_2,
        COUNT
    };

    inline constexpr int WEAPONS_PER_TIER = 5;

    inline constexpr Id TIER_WEAPONS[3][WEAPONS_PER_TIER] = {
        { DAGGER,     SHORT_SWORD, SHORT_SPEAR, AXE,              HAMMER   },
        { LONG_SWORD, SPEAR,       MACE,        SMALL_DOUBLE_AXE, SHIELD   },
        { DOUBLE_AXE, BATTLE_AXE,  CROSSBOW,    BOW,              SHIELD_2 },
    };
}

#endif // OGNENNYOSTROV_WEAPON_H