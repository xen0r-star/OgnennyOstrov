#ifndef OGNENNYOSTROV_GAME_H
#define OGNENNYOSTROV_GAME_H

#include "controllers/client/InputDevice.h"
#include "controllers/client/MenuController.h"
#include "controllers/client/OptionsController.h"
#include "controllers/client/PauseController.h"
#include "controllers/client/PlayerController.h"
#include "core/Settings.h"
#include "models/world/World.h"
#include "views/Camera.h"
#include "views/HudView.h"
#include "views/WorldView.h"
#include "views/menu/EndView.h"
#include "views/menu/MenuView.h"
#include "views/menu/OptionsView.h"
#include "views/menu/PauseView.h"
#include <SFML/Graphics.hpp>

/** Main loop of the client, links the models, the views and the controllers */

enum class GameState {
    Menu,
    Options,
    Playing,
    Paused,
    Victory,
    Defeat
};

class Game {
public:
    Game();

    void run();

private:
    void loadIcon();
    void loadCursors();
    void loadFont();

    void processEvents();
    void handleMenuEvent(const sf::Event& event);
    void handlePlayingEvent(const sf::Event& event);
    void handlePauseEvent(const sf::Event& event);
    void handleEndEvent(const sf::Event& event);

    void update(sf::Time dt);
    void updateWorld(sf::Time dt);

    void render();
    void drawWorld();
    void updateCursor();

    void startGame();
    void openPause();
    void leaveOptions();
    void endGame(GameState endState);
    void resetScreenView();

    sf::RenderWindow window;
    sf::Font font;
    sf::Cursor arrowCursor;
    sf::Cursor handCursor;
    bool handCursorShown = false;

    GameState state = GameState::Menu;
    Settings settings;
    bool optionsFromPause = false;

    World world;

    Camera camera;
    WorldView worldView;
    HudView hudView;
    MenuView menuView;
    OptionsView optionsView;
    PauseView pauseView;
    EndView endView;

    InputDevice inputDevice;
    PlayerController playerController;
    MenuController menuController;
    OptionsController optionsController;
    PauseController pauseController;
};

#endif // OGNENNYOSTROV_GAME_H
