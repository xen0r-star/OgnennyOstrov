#ifndef OGNENNYOSTROV_WEAPON_ATLAS_H
#define OGNENNYOSTROV_WEAPON_ATLAS_H

#include "core/Config.h"
#include "models/weapons/Weapons.h"
#include <array>
#include <cstddef>

// Armes tenues par le joueur : atlas assets/textures/weapons.png + positionnement des mains
// Coordonnees : origine = centre du joueur qui regarde vers le haut (-y), x > 0 = sa droite, unite = pixel de l'atlas
namespace WeaponAtlas {
    constexpr int COLUMNS = 7;
    constexpr int ROWS    = 4;
    constexpr int CELL    = 128;               // une arme = une cellule de 128 x 128
    constexpr int WIDTH   = COLUMNS * CELL;    // 896
    constexpr int HEIGHT  = ROWS * CELL;       // 512

    constexpr float PLAYER_FRAME  = 45.f;                       // taille du joueur dans l'atlas
    constexpr float HAND_DIAMETER = 18.f;
    constexpr float UNIT = PLAYER_DRAW_SIZE / PLAYER_FRAME;     // pixels du jeu par unite de l'atlas

    constexpr float WALL_TOLERANCE = 10.f;   // px : l'arme peut depasser un peu dans le mur
    constexpr float RAISED_GRIP    = 3.f;    // arme relevee : position de la main principale (unites)
    constexpr float RAISED_SCALE   = 0.2f;   // arme relevee : longueur de l'arme (1 = normale)
    constexpr float BLOCK_RAISE    = 0.5f;   // a partir de ce niveau, plus de coup ni de tir

    struct Point {
        float x;
        float y;
    };

    struct Sprite {
        const Weapons::Weapon* weapon;
        int   col;
        int   row;
        int   hands;                     // 1 ou 2
        float length;                    // longueur de l'arme (unites)
        Point offset;                    // centre de la cellule, par rapport au centre du joueur
        Point handRight;
        Point handLeft;
    };

    // Position de l'arme levee : tout est ramene vers la main principale
    struct Pose {
        float scale;       // longueur de l'arme (1 = normale)
        float gripFrom;    // main principale quand l'arme est tendue
        float gripTo;      // main principale dans la pose actuelle

        Point apply(Point p) const;
    };

    // MEME ORDRE que Weapons::ALL : l'indice de Prisoner::weapon sert pour les deux
    inline constexpr std::array<Sprite, 27> SPRITES = {{
        { &Weapons::ASSAULT_RIFLE,     2, 2, 2,  88.0f, { 9.57f, -32.86f }, { 8.0f, -24.0f }, { 6.57f, -46.86f } },  // fusil_assaut
        { &Weapons::BAT,               3, 0, 2,  80.0f, { 8.0f, -44.36f }, { 8.0f, -20.0f }, { 8.0f, -29.9f } },  // batte
        { &Weapons::C4,                3, 1, 1,  36.0f, { 8.0f, -35.25f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // c4
        { &Weapons::CHAINSAW,          1, 2, 2,  65.0f, { 8.0f, -46.0f }, { 8.0f, -20.0f }, { 8.0f, -35.95f } },  // tronconneuse
        { &Weapons::COMBAT_KNIFE,      1, 0, 1,  46.0f, { 8.0f, -35.43f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // couteau_combat
        { &Weapons::CROWBAR,           6, 0, 2,  55.0f, { 8.0f, -39.39f }, { 8.0f, -18.0f }, { 8.0f, -34.3f } },  // pied_de_biche
        { &Weapons::DOUBLE_BARREL,     1, 3, 2,  90.0f, { 8.0f, -42.19f }, { 8.0f, -24.0f }, { 4.17f, -60.38f } },  // double_canon
        { &Weapons::DYNAMITE,          1, 1, 1,  40.0f, { 8.0f, -36.78f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // dynamite
        { &Weapons::FLAMETHROWER,      2, 3, 2,  85.0f, { 0.0f, -28.09f }, { 0.0f, -24.0f }, { 0.0f, -49.34f } },  // lance_flammes
        { &Weapons::GRENADE_LAUNCHER,  3, 3, 2,  70.0f, { 8.0f, -39.19f }, { 8.0f, -24.0f }, { 6.68f, -54.38f } },  // lance_grenades
        { &Weapons::HAMMER,            4, 0, 1,  50.0f, { 7.75f, -42.0f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // marteau
        { &Weapons::KNIFE,             0, 0, 1,  40.0f, { 8.0f, -33.14f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // couteau
        { &Weapons::LMG,               4, 2, 2,  95.0f, { 12.24f, -30.37f }, { 8.0f, -24.0f }, { 6.37f, -46.85f } },  // mitrailleuse
        { &Weapons::MACHETE,           2, 0, 1,  62.0f, { 10.12f, -41.3f }, { 9.06f, -24.0f }, { -14.0f, -22.0f } },  // machette
        { &Weapons::MINE,              0, 1, 2,  36.0f, { 0.0f, -38.16f }, { 11.7f, -24.0f }, { -11.7f, -24.0f } },  // mine
        { &Weapons::MINIGUN,           5, 3, 2,  80.0f, { 0.0f, -32.89f }, { 12.3f, -24.0f }, { -12.3f, -24.0f } },  // minigun
        { &Weapons::MOLOTOV,           2, 1, 1,  50.0f, { 8.0f, -44.69f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // molotov
        { &Weapons::PISTOL,            6, 1, 2,  40.0f, { 8.0f, -37.71f }, { 8.0f, -24.0f }, { 1.14f, -30.29f } },  // pistolet
        { &Weapons::REVOLVER,          0, 2, 2,  42.0f, { 8.0f, -39.34f }, { 8.0f, -24.0f }, { 2.34f, -29.66f } },  // revolver
        { &Weapons::ROCKET_LAUNCHER,   4, 3, 2,  95.0f, { 3.48f, -30.05f }, { 12.46f, -24.0f }, { -4.98f, -30.05f } },  // lance_roquettes
        { &Weapons::SHOTGUN,           0, 3, 2,  92.0f, { 8.0f, -37.43f }, { 8.0f, -24.0f }, { 6.37f, -48.42f } },  // pompe
        { &Weapons::SHOVEL,            5, 0, 2,  90.0f, { 8.0f, -44.23f }, { 8.0f, -20.0f }, { 8.0f, -42.03f } },  // pelle
        { &Weapons::SMG,               3, 2, 2,  62.0f, { 9.82f, -28.17f }, { 8.0f, -24.0f }, { 6.7f, -43.54f } },  // smg
        { &Weapons::SMOKE_GRENADE,     4, 1, 1,  32.0f, { 7.63f, -33.6f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // fumigene
        { &Weapons::SNIPER,            6, 2, 2, 105.0f, { 15.56f, -49.21f }, { 8.0f, -24.0f }, { 6.27f, -56.81f } },  // sniper
        { &Weapons::TASER,             5, 1, 1,  32.0f, { 8.0f, -35.79f }, { 8.0f, -24.0f }, { -14.0f, -22.0f } },  // taser
        { &Weapons::TOMMY_GUN,         5, 2, 2,  80.0f, { 12.96f, -42.54f }, { 8.0f, -24.0f }, { -0.13f, -37.82f } },  // tommy
    }};

    constexpr bool sameOrderAsWeaponList() {
        if (SPRITES.size() != Weapons::ALL.size()) return false;
        for (std::size_t i = 0; i < SPRITES.size(); ++i) {
            if (SPRITES[i].weapon != Weapons::ALL[i]) return false;
        }
        return true;
    }
    static_assert(sameOrderAsWeaponList(), "WeaponAtlas::SPRITES doit etre dans le meme ordre que Weapons::ALL");

    // Sprite de l'arme d'indice `weapon`, nullptr si -1 (mains nues)
    constexpr const Sprite* find(const int weapon) {
        return (weapon >= 0 && static_cast<std::size_t>(weapon) < SPRITES.size()) ? &SPRITES[weapon] : nullptr;
    }

    // Distance du centre du joueur a l'avant de l'arme (sa pointe, ou la main si elle depasse)
    constexpr float reach(const Sprite& s) {
        const float tip  = -s.offset.y + s.length / 2.f;
        const float hand = -s.handRight.y + HAND_DIAMETER / 2.f;
        return tip > hand ? tip : hand;
    }

    constexpr float longestReach() {
        float longest = 0.f;
        for (const Sprite& s : SPRITES) {
            if (reach(s) > longest) longest = reach(s);
        }
        return longest;
    }

    // Niveau de relevage 0..1 pour tenir devant un mur a `wallDistance` px (Prisoner::getWallDistance)
    float raiseNeeded(float reachForward, float gripForward, float wallDistance);
    float raiseNeeded(const Sprite& s, float wallDistance);

    bool isBlocked(const Sprite& s, float wallDistance);   // arme trop relevee : pas de coup ni de tir
    Pose poseFor(float gripForward, float raise);
}

#endif // OGNENNYOSTROV_WEAPON_ATLAS_H
