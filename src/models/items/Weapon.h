//
// Created by amine on 29/11/2026.
//

#ifndef OGNENNYOSTROV_WEAPON_H
#define OGNENNYOSTROV_WEAPON_H

#include "models/weapons/Weapons.h"
#include <array>
#include <cstddef>

// Contenu des coffres : les armes de Weapons::ALL réparties en 3 paliers
namespace Weapons {
    inline constexpr int TIER_COUNT       = 3;   // 0 = commun, 1 = rare, 2 = épique
    inline constexpr int WEAPONS_PER_TIER = 9;

    inline constexpr std::array<std::array<const Weapon*, WEAPONS_PER_TIER>, TIER_COUNT> TIER_WEAPONS = {{
        // 0 : commun - armes simples, faibles dégâts
        {{ &KNIFE, &COMBAT_KNIFE, &BAT, &CROWBAR, &SHOVEL, &HAMMER, &PISTOL, &TASER, &SMOKE_GRENADE }},
        // 1 : rare - armes solides
        {{ &MACHETE, &CHAINSAW, &REVOLVER, &SMG, &SHOTGUN, &MOLOTOV, &DYNAMITE, &MINE, &TOMMY_GUN }},
        // 2 : épique - armes lourdes et explosifs
        {{ &ASSAULT_RIFLE, &SNIPER, &DOUBLE_BARREL, &LMG, &MINIGUN, &FLAMETHROWER, &GRENADE_LAUNCHER, &ROCKET_LAUNCHER, &C4 }},
    }};

    // Indice d'une arme dans Weapons::ALL (celui que Character::setWeapon attend), -1 si absente
    constexpr int indexOf(const Weapon* weapon) {
        for (std::size_t i = 0; i < ALL.size(); ++i) {
            if (ALL[i] == weapon) return static_cast<int>(i);
        }
        return -1;
    }

    // Chaque arme des paliers doit exister dans Weapons::ALL
    constexpr bool tiersAreValid() {
        for (const auto& tier : TIER_WEAPONS) {
            for (const Weapon* weapon : tier) {
                if (indexOf(weapon) < 0) return false;
            }
        }
        return true;
    }
    static_assert(tiersAreValid(), "TIER_WEAPONS contient une arme absente de Weapons::ALL");
}

#endif // OGNENNYOSTROV_WEAPON_H
