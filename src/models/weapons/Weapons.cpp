#include "models/weapons/Weapons.h"

namespace Weapons {
    int indexOf(const Weapon* weapon) {
        for (std::size_t i = 0; i < ALL.size(); ++i) {
            if (ALL[i] == weapon) return static_cast<int>(i);
        }
        return -1;
    }

    WeaponState::WeaponState(const Weapon& weapon)
        : type(&weapon),
          ammo(weapon.magazine),
          cooldown(0.f),
          reload(0.f) {}
}
