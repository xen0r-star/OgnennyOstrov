#include "core/Game.h"

#include "core/Config.h"
#include "views/menu/Drawing.h"
#include <SFML/Window/Event.hpp>
#include <algorithm>
#include <ctime>
#include <iostream>

#ifdef _WIN32
    #include <Windows.h>
#endif

namespace {
    constexpr float MAX_FRAME_TIME = 0.05f;

    // The menus are designed for a screen of this height and then scaled
    constexpr float SCREEN_VIEW_HEIGHT = 1200.f;
}

Game::Game()
    : m_handCursorShown(false),
      m_state(GameState::Menu),
      m_optionsFromPause(false) {
    #ifdef _WIN32
        m_window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Default);
        ShowWindow(m_window.getSystemHandle(), SW_MAXIMIZE);
    #else
        m_window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Fullscreen);
    #endif

    m_window.setVerticalSyncEnabled(true);

    loadIcon();
    loadCursors();
    loadFont();
}

void Game::loadIcon() {
    sf::Image icon;
    if (!icon.loadFromFile("assets/textures/icon.png")) {
        std::cerr << "Cannot load assets/textures/icon.png" << std::endl;
        return;
    }

    m_window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
}

void Game::loadCursors() {
    if (!m_arrowCursor.loadFromSystem(sf::Cursor::Arrow)) std::cerr << "Cannot load the arrow cursor" << std::endl;
    if (!m_handCursor.loadFromSystem(sf::Cursor::Hand)) std::cerr << "Cannot load the hand cursor" << std::endl;
}

void Game::loadFont() {
    if (!m_font.loadFromFile("assets/fonts/LilitaOne-Regular.ttf")) {
        std::cerr << "Cannot load assets/fonts/LilitaOne-Regular.ttf" << std::endl;
        m_window.close();
    }
}

void Game::run() {
    sf::Clock clock;

    while (m_window.isOpen()) {
        const sf::Time dt = std::min(clock.restart(), sf::seconds(MAX_FRAME_TIME));

        processEvents();
        update(dt);
        render();
    }
}

void Game::startGame() {
    m_optionsFromPause = false;
    m_playerController.disarm();

    m_world.start(static_cast<int>(std::time(nullptr)));
    m_worldView.reset(m_world, m_settings.getCharacter());

    m_camera.resize(m_window.getSize());
    m_camera.snapTo(m_world.getPlayer().getPosition(), m_world.getCameraShake());

    m_state = GameState::Playing;
}

void Game::openPause() {
    m_state = GameState::Paused;
    m_pauseController.reset();
    resetScreenView();
}

void Game::leaveOptions() {
    m_state = m_optionsFromPause ? GameState::Paused : GameState::Menu;
    m_optionsFromPause = false;
}

void Game::endGame(const GameState endState) {
    m_state = endState;
    resetScreenView();
}

void Game::processEvents() {
    if (m_state != GameState::Playing) resetScreenView();

    sf::Event event;
    while (m_window.pollEvent(event)) {
        m_inputDevice.handleEvent(event, m_state == GameState::Playing);

        if (event.type == sf::Event::Closed) {
            m_window.close();
            continue;
        }

        if (event.type == sf::Event::Resized) m_camera.resize(m_window.getSize());

        if (event.type == sf::Event::LostFocus && m_state == GameState::Playing) {
            openPause();
            continue;
        }

        switch (m_state) {
            case GameState::Menu:
                handleMenuEvent(event);
                break;

            case GameState::Options:
                m_optionsController.handleEvent(event, m_window, m_settings);
                break;

            case GameState::Playing:
                handlePlayingEvent(event);
                break;

            case GameState::Paused:
                handlePauseEvent(event);
                break;

            case GameState::Victory:
            case GameState::Defeat:
                handleEndEvent(event);
                break;
        }
    }
}

void Game::handleMenuEvent(const sf::Event& event) {
    switch (m_menuController.handleEvent(event, m_window)) {
        case MenuAction::Play:
            startGame();
            break;

        case MenuAction::Options:
            m_state = GameState::Options;
            break;

        case MenuAction::Quit:
            m_window.close();
            break;

        case MenuAction::Multiplayer:
        case MenuAction::None:
            break;
    }
}

void Game::handlePlayingEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;

    if (event.key.code == sf::Keyboard::Escape) openPause();
    else if (event.key.code == sf::Keyboard::E) m_world.interact();
    else if (event.key.code == sf::Keyboard::R) m_world.getPlayer().startReload();
}

void Game::handlePauseEvent(const sf::Event& event) {
    switch (m_pauseController.handleEvent(event, m_window)) {
        case PauseAction::Resume:
            m_playerController.disarm();
            m_state = GameState::Playing;
            break;

        case PauseAction::Options:
            m_optionsFromPause = true;
            m_state = GameState::Options;
            break;

        case PauseAction::Quit:
            m_state = GameState::Menu;
            resetScreenView();
            break;

        case PauseAction::None:
            break;
    }
}

void Game::handleEndEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;

    if (event.key.code == sf::Keyboard::Enter) startGame();
    else if (event.key.code == sf::Keyboard::Escape) m_state = GameState::Menu;
}

void Game::update(const sf::Time dt) {
    if (m_state == GameState::Options && m_optionsController.takeBackRequest()) leaveOptions();
    if (m_state == GameState::Playing) updateWorld(dt);
}

// The views are updated between the steps, before the characters push each other
void Game::updateWorld(const sf::Time dt) {
    m_playerController.update(m_world.getPlayer(), m_window, m_camera.getView());
    m_world.updatePlayer(dt);

    m_world.updateOpponents(dt);
    m_worldView.updateOpponents(dt, m_world);
    m_world.resolveFights();

    m_world.updateGuardians(dt);
    m_worldView.updateGuardians(dt, m_world);
    m_world.separateGuardians();

    m_world.updateBotGoals();

    if (m_world.isLost()) {
        endGame(GameState::Defeat);
        return;
    }
    if (m_world.isWon()) {
        endGame(GameState::Victory);
        return;
    }

    m_camera.follow(m_world.getPlayer().getPosition(), m_world.getCameraShake(), dt);
    m_worldView.updatePlayer(dt, m_world);
}

void Game::resetScreenView() {
    const sf::Vector2f size(m_window.getSize());
    const float scale = size.y / SCREEN_VIEW_HEIGHT;

    m_window.setView(sf::View(sf::FloatRect(0.f, 0.f, size.x / scale, size.y / scale)));
}

void Game::drawWorld() {
    m_worldView.draw(m_window, m_world, m_camera.getView(), m_settings.getCharacter());
    resetScreenView();
}

void Game::render() {
    m_window.clear(sf::Color(30, 30, 30));

    // Every other screen is drawn on top of the game
    const bool showWorld = m_state != GameState::Menu && (m_state != GameState::Options || m_optionsFromPause);
    if (showWorld) drawWorld();
    else resetScreenView();

    switch (m_state) {
        case GameState::Menu:
            m_menuView.draw(m_window, m_font, m_menuController.getSelection());
            break;

        case GameState::Options:
            m_optionsView.draw(m_window, m_font, m_settings, m_optionsController.getSelection(),
                             m_inputDevice.isKeyNavigation(), m_optionsFromPause);
            break;

        case GameState::Playing:
            m_hudView.draw(m_window, m_font, m_world);
            break;

        case GameState::Paused:
            m_pauseView.draw(m_window, m_font, m_pauseController.getSelection());
            break;

        case GameState::Victory:
            m_endView.drawVictory(m_window, m_font, m_inputDevice.isGamepad());
            break;

        case GameState::Defeat:
            m_endView.drawDefeat(m_window, m_font, m_inputDevice.isGamepad());
            break;
    }

    drawBrightnessVeil(m_window, m_settings.getBrightness());
    updateCursor();
    m_window.display();
}

void Game::updateCursor() {
    if (buttonHovered != m_handCursorShown) {
        m_handCursorShown = buttonHovered;
        m_window.setMouseCursor(m_handCursorShown ? m_handCursor : m_arrowCursor);
    }
    buttonHovered = false;
}
