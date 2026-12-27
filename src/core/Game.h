#ifndef GAME_H
#define GAME_H

#include "Settings.h"
#include "core/Config.h"

#include <SFML/Graphics.hpp>

#include "views/MapView.h"
#include "views/menu/MenuView.h"
#include "views/menu/OptionsView.h"
#include "views/menu/PauseView.h"
#include "views/PrisonerView.h"
#include "views/CombatView.h"
#include "views/FogView.h"
#include "views/HudView.h"

#include "controllers/client/PlayerController.h"
#include "models/entities/Bot.h"
#include "models/entities/Player.h"
#include "models/entities/Character.h"
#include "models/entities/Guardian.h"
#include "models/weapons/Combat.h"

#include <vector>

enum class GameState {
    Menu,
    Options,
    Playing,
    Paused ,
    Victory ,
    Defeat
};

// An opponent = another prisoner played by the computer:
// his brain and body (Bot), his drawing (PrisonerView), what his gun fires (Combat) and his skin in player.png
struct Opponent {
    Bot bot;
    PrisonerView view;
    Combat combat;
    int skin = 0;
};

// Somebody who fights: the player or an opponent (his body, and what his weapon fires)
struct Fighter {
    Character* body;
    Combat* combat;
    Opponent* opponent;   // nullptr for the player
};

// A warden of the prison: he walks along the paths and reveals the prisoners he sees
struct WardenUnit {
    Guardian warden;
    PrisonerView view;
};

class Game {
public:
    Game();
    ~Game();

    void run();
private:
    void processEvents();
    void update(sf::Time deltaTime);
    void render();
    void drawWorld();
    void drawHud();
    void drawVictory();
    void drawDefeat();
    void drawOpponentHealth(const Opponent& opponent);

    void startGame();
    void resetScreenView();
    void openPause();

    void updateCamera();
    void followPlayer(sf::Time dt, bool snap);
    void tryOpenDoor();
    void spawnOpponents(int seed);
    void spawnWardens(int seed);
    void updateWardens(sf::Time deltaTime);
    void drawVisionCone(const Guardian& warden);
    void drawRevealMarker(const Character& target);
    void updateOpponents(sf::Time deltaTime);
    std::vector<Fighter> fighters();
    const Character& chooseTarget(const Opponent& self, const std::vector<Fighter>& everybody) const;
    bool smokeBetween(sf::Vector2f from, sf::Vector2f to, const std::vector<Fighter>& everybody) const;
    void hurt(const Fighter& victim, float damage, const Fighter& attacker);
    void updateBotGoals();
    bool openChestNear(Character& who);

    sf::RenderWindow window;
    sf::View camera;
    sf::Vector2f cameraCenter{0.f, 0.f};
    GameState state = GameState::Menu;

    // Menu data
    sf::Font font;
    Settings settings;
    MenuView menu;
    OptionsView options;
    PauseView pause;
    bool optionsFromPause = false;
    bool usingPad = false;

    sf::Cursor arrowCursor;
    sf::Cursor handCursor;
    bool handCursorShown = false;

    // Game data
    Map map;
    MapView mapView;

    Player prisoner{{0.f, 0.f}};
    PrisonerView prisonerView;
    Combat combat;
    CombatView combatView;
    FogView fogView;
    HudView hudView;
    PlayerController playerController;

    std::vector<Opponent> opponents;
    std::vector<WardenUnit> wardens;
    int kills = 0;   // opponents eliminated by the player in this game
    float periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;   // time before everybody's position is revealed
};

#endif // GAME_H