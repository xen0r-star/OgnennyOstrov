#include "models/items/ChestLoot.h"

/** Checks at compile time that every weapon of the chests really exists */

namespace {
    constexpr bool isKnownWeapon(const Weapons::Weapon* searched) {
        for (const Weapons::Weapon* weapon : Weapons::ALL) {
            if (weapon == searched) return true;
        }
        return false;
    }

    constexpr bool areTiersValid() {
        for (const auto& tier : Weapons::TIER_WEAPONS) {
            for (const Weapons::Weapon* weapon : tier) {
                if (!isKnownWeapon(weapon)) return false;
            }
        }
        return true;
    }

    static_assert(areTiersValid(), "TIER_WEAPONS has a weapon that is not in Weapons::ALL");
}
