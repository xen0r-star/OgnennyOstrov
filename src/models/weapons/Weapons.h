#ifndef OGNENNYOSTROV_WEAPONS_H
#define OGNENNYOSTROV_WEAPONS_H

#include <array>
#include <cstddef>

/** Every weapon of the game with its stats */

namespace Weapons {
    enum class WeaponKind {
        Melee,
        Ranged,
        Thrown,
        Placed
    };

    enum class AttackStyle {
        None,
        Swing,
        Stab,
        Saw,
        Bullet,
        Pellets,
        Flame,
        Rocket,
        Grenade,
        Taser,
        Molotov,
        Dynamite,
        Smoke,
        C4,      // a second press makes it explode
        Mine     // explodes when somebody walks on it
    };

    // Speeds and distances are in pixels, times in seconds, angles in degrees
    struct Weapon {
        const char* name = "";
        WeaponKind  kind = WeaponKind::Melee;
        float       damage = 0.f;
        float       fireRate = 1.f;    // attacks per second
        float       range = 0.f;
        int         magazine = 0;      // 0 for unlimited
        float       reloadTime = 0.f;
        bool        automatic = false;
        AttackStyle style = AttackStyle::None;
        float       speed = 0.f;
        float       spread = 0.f;
        int         pellets = 1;
        float       blast = 0.f;       // radius of the explosion, fire or smoke
        float       fuse = 0.f;        // delay before a dynamite explodes or a mine is armed
        float       arc = 0.f;

        explicit constexpr Weapon(const char* name = "", const WeaponKind kind = WeaponKind::Melee) {
            this->name = name;
            this->kind = kind;
        }

        // Each method returns a changed copy, so a weapon can be described in one constexpr line
        [[nodiscard]] constexpr Weapon Damage(const float v)   const { Weapon w = *this; w.damage     = v;    return w; }
        [[nodiscard]] constexpr Weapon FireRate(const float v) const { Weapon w = *this; w.fireRate   = v;    return w; }
        [[nodiscard]] constexpr Weapon Range(const float v)    const { Weapon w = *this; w.range      = v;    return w; }
        [[nodiscard]] constexpr Weapon Magazine(const int v)   const { Weapon w = *this; w.magazine   = v;    return w; }
        [[nodiscard]] constexpr Weapon Reload(const float v)   const { Weapon w = *this; w.reloadTime = v;    return w; }
        [[nodiscard]] constexpr Weapon Automatic()             const { Weapon w = *this; w.automatic  = true; return w; }
        [[nodiscard]] constexpr Weapon Style(const AttackStyle v) const { Weapon w = *this; w.style   = v;    return w; }
        [[nodiscard]] constexpr Weapon Speed(const float v)    const { Weapon w = *this; w.speed      = v;    return w; }
        [[nodiscard]] constexpr Weapon Spread(const float v)   const { Weapon w = *this; w.spread     = v;    return w; }
        [[nodiscard]] constexpr Weapon Pellets(const int v)    const { Weapon w = *this; w.pellets    = v;    return w; }
        [[nodiscard]] constexpr Weapon Blast(const float v)    const { Weapon w = *this; w.blast      = v;    return w; }
        [[nodiscard]] constexpr Weapon Fuse(const float v)     const { Weapon w = *this; w.fuse       = v;    return w; }
        [[nodiscard]] constexpr Weapon Arc(const float v)      const { Weapon w = *this; w.arc        = v;    return w; }
    };

    inline constexpr auto KNIFE = Weapon("Knife", WeaponKind::Melee)
        .Style(AttackStyle::Stab)
        .Damage(15)
        .FireRate(3)
        .Range(35);

    inline constexpr auto COMBAT_KNIFE = Weapon("Combat knife", WeaponKind::Melee)
        .Style(AttackStyle::Stab)
        .Damage(20)
        .FireRate(2.5f)
        .Range(40);

    inline constexpr auto MACHETE = Weapon("Machete", WeaponKind::Melee)
        .Style(AttackStyle::Swing).Arc(120)
        .Damage(30)
        .FireRate(1.8f)
        .Range(60);

    inline constexpr auto BAT = Weapon("Bat", WeaponKind::Melee)
        .Style(AttackStyle::Swing).Arc(130)
        .Damage(25)
        .FireRate(1.5f)
        .Range(60);

    inline constexpr auto CROWBAR = Weapon("Crowbar", WeaponKind::Melee)
        .Style(AttackStyle::Swing).Arc(110)
        .Damage(26)
        .FireRate(1.6f)
        .Range(55);

    inline constexpr auto HAMMER = Weapon("Hammer", WeaponKind::Melee)
        .Style(AttackStyle::Swing).Arc(100)
        .Damage(28)
        .FireRate(1.5f)
        .Range(50);

    inline constexpr auto SHOVEL = Weapon("Shovel", WeaponKind::Melee)
        .Style(AttackStyle::Swing).Arc(140)
        .Damage(28)
        .FireRate(1.4f)
        .Range(70);

    inline constexpr auto CHAINSAW = Weapon("Chainsaw", WeaponKind::Melee)
        .Style(AttackStyle::Saw).Arc(50)
        .Damage(8)
        .FireRate(10)
        .Range(55)
        .Automatic();

    inline constexpr auto PISTOL = Weapon("Pistol", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1500).Spread(1.5f)
        .Damage(20)
        .FireRate(4)
        .Range(400)
        .Magazine(12)
        .Reload(1.5f);

    inline constexpr auto REVOLVER = Weapon("Revolver", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1600).Spread(1)
        .Damage(45)
        .FireRate(1.5f)
        .Range(450)
        .Magazine(6)
        .Reload(2.5f);

    inline constexpr auto TASER = Weapon("Taser", WeaponKind::Ranged)
        .Style(AttackStyle::Taser)
        .Damage(5)
        .FireRate(1)
        .Range(120)
        .Magazine(2)
        .Reload(2);

    inline constexpr auto SMG = Weapon("SMG", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1500).Spread(4)
        .Damage(12)
        .FireRate(12)
        .Range(350)
        .Magazine(30)
        .Reload(1.8f)
        .Automatic();

    inline constexpr auto TOMMY_GUN = Weapon("Tommy gun", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1400).Spread(4.5f)
        .Damage(14)
        .FireRate(11)
        .Range(380)
        .Magazine(50)
        .Reload(2.6f)
        .Automatic();

    inline constexpr auto ASSAULT_RIFLE = Weapon("Assault rifle", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1700).Spread(2.5f)
        .Damage(18)
        .FireRate(9)
        .Range(550)
        .Magazine(30)
        .Reload(2.2f)
        .Automatic();

    inline constexpr auto SNIPER = Weapon("Sniper rifle", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(3200)
        .Damage(90)
        .FireRate(0.8f)
        .Range(1000)
        .Magazine(5)
        .Reload(3);

    inline constexpr auto SHOTGUN = Weapon("Shotgun", WeaponKind::Ranged)
        .Style(AttackStyle::Pellets).Pellets(8).Speed(1300).Spread(8)
        .Damage(80)
        .FireRate(1.1f)
        .Range(250)
        .Magazine(6)
        .Reload(3);

    inline constexpr auto DOUBLE_BARREL = Weapon("Double-barrel", WeaponKind::Ranged)
        .Style(AttackStyle::Pellets).Pellets(14).Speed(1300).Spread(10)
        .Damage(100)
        .FireRate(0.8f)
        .Range(220)
        .Magazine(2)
        .Reload(2);

    inline constexpr auto LMG = Weapon("Light machine gun", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1700).Spread(3.5f)
        .Damage(16)
        .FireRate(10)
        .Range(600)
        .Magazine(100)
        .Reload(4.5f)
        .Automatic();

    inline constexpr auto MINIGUN = Weapon("Minigun", WeaponKind::Ranged)
        .Style(AttackStyle::Bullet).Speed(1800).Spread(5)
        .Damage(10)
        .FireRate(25)
        .Range(550)
        .Magazine(200)
        .Reload(6)
        .Automatic();

    inline constexpr auto FLAMETHROWER = Weapon("Flamethrower", WeaponKind::Ranged)
        .Style(AttackStyle::Flame).Speed(430).Spread(8)
        .Damage(6)
        .FireRate(20)
        .Range(180)
        .Magazine(100)
        .Reload(3)
        .Automatic();

    inline constexpr auto GRENADE_LAUNCHER = Weapon("Grenade launcher", WeaponKind::Ranged)
        .Style(AttackStyle::Grenade).Speed(650).Blast(95)
        .Damage(70)
        .FireRate(0.8f)
        .Range(500)
        .Magazine(1)
        .Reload(2);

    inline constexpr auto ROCKET_LAUNCHER = Weapon("Minigun rocket launcher", WeaponKind::Ranged)
        .Style(AttackStyle::Rocket).Speed(1100).Blast(125)
        .Damage(120)
        .FireRate(25)
        .Range(700)
        .Magazine(1000)
        .Reload(3)
        .Automatic();

    inline constexpr auto MOLOTOV = Weapon("Molotov", WeaponKind::Thrown)
        .Style(AttackStyle::Molotov).Speed(650).Blast(75).Reload(1)
        .Damage(20)
        .FireRate(0.7f)
        .Range(350)
        .Magazine(1);

    inline constexpr auto DYNAMITE = Weapon("Dynamite", WeaponKind::Thrown)
        .Style(AttackStyle::Dynamite).Speed(650).Blast(110).Fuse(2).Reload(1)
        .Damage(90)
        .FireRate(0.7f)
        .Range(300)
        .Magazine(1);

    inline constexpr auto SMOKE_GRENADE = Weapon("Smoke grenade", WeaponKind::Thrown)
        .Style(AttackStyle::Smoke).Speed(650).Blast(100).Fuse(0.5f).Reload(1)
        .Damage(0)
        .FireRate(0.7f)
        .Range(300)
        .Magazine(1);

    inline constexpr auto C4 = Weapon("C4", WeaponKind::Placed)
        .Style(AttackStyle::C4).Blast(140).Reload(1.2f)
        .Damage(150)
        .FireRate(0.5f)
        .Range(40)
        .Magazine(1);

    inline constexpr auto MINE = Weapon("Mine", WeaponKind::Placed)
        .Style(AttackStyle::Mine).Blast(100).Fuse(1.2f).Reload(1.2f)
        .Damage(80)
        .FireRate(0.5f)
        .Range(30)
        .Magazine(1);

    inline constexpr std::array<const Weapon*, 27> ALL = {
        &ASSAULT_RIFLE,
        &BAT,
        &C4,
        &CHAINSAW,
        &COMBAT_KNIFE,
        &CROWBAR,
        &DOUBLE_BARREL,
        &DYNAMITE,
        &FLAMETHROWER,
        &GRENADE_LAUNCHER,
        &HAMMER,
        &KNIFE,
        &LMG,
        &MACHETE,
        &MINE,
        &MINIGUN,
        &MOLOTOV,
        &PISTOL,
        &REVOLVER,
        &ROCKET_LAUNCHER,
        &SHOTGUN,
        &SHOVEL,
        &SMG,
        &SMOKE_GRENADE,
        &SNIPER,
        &TASER,
        &TOMMY_GUN,
    };

    // Index in ALL, -1 if the weapon is unknown
    int indexOf(const Weapon* weapon);

    struct WeaponState {
        const Weapon* type = &KNIFE;
        int ammo = 0;
        float cooldown = 0.f;
        float reload = 0.f;   // time left, 0 when not reloading

        explicit WeaponState(const Weapon& weapon = KNIFE);
    };
}

#endif // OGNENNYOSTROV_WEAPONS_H
