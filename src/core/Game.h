#ifndef GAME_H
#define GAME_H

#include "Settings.h"

#include <SFML/Graphics.hpp>

#include "views/MapView.h"
#include "views/menu/MenuView.h"
#include "views/menu/OptionsView.h"
#include "views/menu/PauseView.h"
#include "views/PrisonerView.h"
#include "views/CombatView.h"
#include "views/FogView.h"

#include "controllers/client/PlayerController.h"
#include "models/entities/Bot.h"
#include "models/entities/Prisoner.h"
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

// A guard = his brain and body (Bot), his drawing (PrisonerView) and what his gun fires (Combat)
struct Guard {
    Bot bot;
    PrisonerView view;
    Combat combat;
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
    void drawGuardHealth(const Guard& guard);

    void startGame();
    void resetScreenView();
    void openPause();

    void updateCamera();
    void followPlayer(sf::Time dt, bool snap);
    void tryOpenDoor();
    bool tryOpenChest();
    void spawnGuards(sf::Vector2f around, int seed);
    void updateGuards(sf::Time deltaTime);
    void hurtGuard(Guard& guard, float damage);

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

    Prisoner prisoner{{0.f, 0.f}};
    PrisonerView prisonerView;
    Combat combat;
    CombatView combatView;
    FogView fogView;
    PlayerController playerController;

    std::vector<Guard> guards;
};

#endif // GAME_H
