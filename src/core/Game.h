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

    sf::RenderWindow m_window;
    sf::Font m_font;
    sf::Cursor m_arrowCursor;
    sf::Cursor m_handCursor;
    bool m_handCursorShown;

    GameState m_state;
    Settings m_settings;
    bool m_optionsFromPause;

    World m_world;

    Camera m_camera;
    WorldView m_worldView;
    HudView m_hudView;
    MenuView m_menuView;
    OptionsView m_optionsView;
    PauseView m_pauseView;
    EndView m_endView;

    InputDevice m_inputDevice;
    PlayerController m_playerController;
    MenuController m_menuController;
    OptionsController m_optionsController;
    PauseController m_pauseController;
};

#endif // OGNENNYOSTROV_GAME_H
