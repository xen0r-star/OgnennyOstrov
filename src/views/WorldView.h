#ifndef OGNENNYOSTROV_WORLDVIEW_H
#define OGNENNYOSTROV_WORLDVIEW_H

#include "models/world/World.h"
#include "views/CombatView.h"
#include "views/FogView.h"
#include "views/MapView.h"
#include "views/PrisonerView.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Time.hpp>
#include <vector>

/** Draws the whole world with its characters, from the ground to the fog */

class WorldView {
public:
    void reset(const World& world, int playerSkin);

    void updatePlayer(sf::Time dt, const World& world);
    void updateOpponents(sf::Time dt, const World& world);
    void updateGuardians(sf::Time dt, const World& world);

    void draw(sf::RenderWindow& window, const World& world, const sf::View& camera, int playerSkin);

private:
    struct OpponentView {
        PrisonerView body;
        int skin = 0;
    };

    static void drawVisionCone(sf::RenderWindow& window, const Guardian& guardian, const Map& map);
    static void drawRevealMarker(sf::RenderWindow& window, const Character& target);
    static void drawHealth(sf::RenderWindow& window, const Character& character);

    MapView m_mapView;
    CombatView m_combatView;
    FogView m_fogView;

    PrisonerView m_playerView;
    std::vector<OpponentView> m_opponentViews;   // the index is the id of the opponent
    std::vector<PrisonerView> m_guardianViews;
};

#endif // OGNENNYOSTROV_WORLDVIEW_H
