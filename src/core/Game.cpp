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

Game::Game() {
    #ifdef _WIN32
        window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Default);
        ShowWindow(window.getSystemHandle(), SW_MAXIMIZE);
    #else
        window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Fullscreen);
    #endif

    window.setVerticalSyncEnabled(true);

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

    window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
}

void Game::loadCursors() {
    if (!arrowCursor.loadFromSystem(sf::Cursor::Arrow)) std::cerr << "Cannot load the arrow cursor" << std::endl;
    if (!handCursor.loadFromSystem(sf::Cursor::Hand)) std::cerr << "Cannot load the hand cursor" << std::endl;
}

void Game::loadFont() {
    if (!font.loadFromFile("assets/fonts/LilitaOne-Regular.ttf")) {
        std::cerr << "Cannot load assets/fonts/LilitaOne-Regular.ttf" << std::endl;
        window.close();
    }
}

void Game::run() {
    sf::Clock clock;

    while (window.isOpen()) {
        const sf::Time dt = std::min(clock.restart(), sf::seconds(MAX_FRAME_TIME));

        processEvents();
        update(dt);
        render();
    }
}

void Game::startGame() {
    optionsFromPause = false;
    playerController.disarm();

    world.start(static_cast<int>(std::time(nullptr)));
    worldView.reset(world, settings.character);

    camera.resize(window.getSize());
    camera.snapTo(world.getPlayer().getPosition(), world.getCameraShake());

    state = GameState::Playing;
}

void Game::openPause() {
    state = GameState::Paused;
    pauseController.reset();
    resetScreenView();
}

void Game::leaveOptions() {
    state = optionsFromPause ? GameState::Paused : GameState::Menu;
    optionsFromPause = false;
}

void Game::endGame(const GameState endState) {
    state = endState;
    resetScreenView();
}

void Game::processEvents() {
    if (state != GameState::Playing) resetScreenView();

    sf::Event event;
    while (window.pollEvent(event)) {
        inputDevice.handleEvent(event, state == GameState::Playing);

        if (event.type == sf::Event::Closed) {
            window.close();
            continue;
        }

        if (event.type == sf::Event::Resized) camera.resize(window.getSize());

        if (event.type == sf::Event::LostFocus && state == GameState::Playing) {
            openPause();
            continue;
        }

        switch (state) {
            case GameState::Menu:
                handleMenuEvent(event);
                break;

            case GameState::Options:
                optionsController.handleEvent(event, window, settings);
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
    switch (menuController.handleEvent(event, window)) {
        case MenuAction::Play:
            startGame();
            break;

        case MenuAction::Options:
            state = GameState::Options;
            break;

        case MenuAction::Quit:
            window.close();
            break;

        case MenuAction::Multiplayer:
        case MenuAction::None:
            break;
    }
}

void Game::handlePlayingEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;

    if (event.key.code == sf::Keyboard::Escape) openPause();
    else if (event.key.code == sf::Keyboard::E) world.interact();
    else if (event.key.code == sf::Keyboard::R) world.getPlayer().startReload();
}

void Game::handlePauseEvent(const sf::Event& event) {
    switch (pauseController.handleEvent(event, window)) {
        case PauseAction::Resume:
            playerController.disarm();
            state = GameState::Playing;
            break;

        case PauseAction::Options:
            optionsFromPause = true;
            state = GameState::Options;
            break;

        case PauseAction::Quit:
            state = GameState::Menu;
            resetScreenView();
            break;

        case PauseAction::None:
            break;
    }
}

void Game::handleEndEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;

    if (event.key.code == sf::Keyboard::Enter) startGame();
    else if (event.key.code == sf::Keyboard::Escape) state = GameState::Menu;
}

void Game::update(const sf::Time dt) {
    if (state == GameState::Options && optionsController.takeBackRequest()) leaveOptions();
    if (state == GameState::Playing) updateWorld(dt);
}

// The views are updated between the steps, before the characters push each other
void Game::updateWorld(const sf::Time dt) {
    playerController.update(world.getPlayer(), window, camera.getView());
    world.updatePlayer(dt);

    world.updateOpponents(dt);
    worldView.updateOpponents(dt, world);
    world.resolveFights();

    world.updateGuardians(dt);
    worldView.updateGuardians(dt, world);
    world.separateGuardians();

    world.updateBotGoals();

    if (world.isLost()) {
        endGame(GameState::Defeat);
        return;
    }
    if (world.isWon()) {
        endGame(GameState::Victory);
        return;
    }

    camera.follow(world.getPlayer().getPosition(), world.getCameraShake(), dt);
    worldView.updatePlayer(dt, world);
}

void Game::resetScreenView() {
    const sf::Vector2f size(window.getSize());
    const float scale = size.y / SCREEN_VIEW_HEIGHT;

    window.setView(sf::View(sf::FloatRect(0.f, 0.f, size.x / scale, size.y / scale)));
}

void Game::drawWorld() {
    worldView.draw(window, world, camera.getView(), settings.character);
    resetScreenView();
}

void Game::render() {
    window.clear(sf::Color(30, 30, 30));

    // Every other screen is drawn on top of the game
    const bool showWorld = state != GameState::Menu && (state != GameState::Options || optionsFromPause);
    if (showWorld) drawWorld();
    else resetScreenView();

    switch (state) {
        case GameState::Menu:
            menuView.draw(window, font, menuController.getSelection());
            break;

        case GameState::Options:
            optionsView.draw(window, font, settings, optionsController.getSelection(),
                             inputDevice.isKeyNavigation(), optionsFromPause);
            break;

        case GameState::Playing:
            hudView.draw(window, font, world);
            break;

        case GameState::Paused:
            pauseView.draw(window, font, pauseController.getSelection());
            break;

        case GameState::Victory:
            endView.drawVictory(window, font, inputDevice.isGamepad());
            break;

        case GameState::Defeat:
            endView.drawDefeat(window, font, inputDevice.isGamepad());
            break;
    }

    drawBrightnessVeil(window, settings.brightness);
    updateCursor();
    window.display();
}

void Game::updateCursor() {
    if (buttonHovered != handCursorShown) {
        handCursorShown = buttonHovered;
        window.setMouseCursor(handCursorShown ? handCursor : arrowCursor);
    }
    buttonHovered = false;
}
