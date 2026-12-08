#include "core/Game.h"

#include "../models/map/MapGenerator.h"
#include "Config.h"
#include "core/Settings.h"
#include "models/map/Tiles.h"
#include "views/MapView.h"
#include "models/weapons/Weapons.h"
#include "views/Weapons.h"
#include "views/menu/Drawing.h"
#include "views/menu/MenuView.h"
#include <SFML/Window/Event.hpp>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <iostream>
#include <random>
#include <string>

#ifdef _WIN32
    #include <Windows.h>
#endif

Game::~Game() = default;

Game::Game() {
    #ifdef _WIN32
        window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Default);
        ShowWindow(window.getSystemHandle(), SW_MAXIMIZE);
    #else
        window.create(sf::VideoMode::getDesktopMode(), WINDOW_TITLE, sf::Style::Fullscreen);
    #endif

    window.setVerticalSyncEnabled(true);

    if (!arrowCursor.loadFromSystem(sf::Cursor::Arrow)) std::cerr << "Cannot load the arrow cursor" << std::endl;
    if (!handCursor.loadFromSystem(sf::Cursor::Hand))   std::cerr << "Cannot load the hand cursor" << std::endl;

    if (!font.loadFromFile("assets/fonts/LilitaOne-Regular.ttf")) {
        std::cerr << "Cannot load assets/fonts/LilitaOne-Regular.ttf" << std::endl;
        window.close();
    }
}

void Game::startGame() {
    optionsFromPause = false;
    combat.clear();
    playerController.disarm();

    const int seed = static_cast<int>(std::time(nullptr));
    map = MapGenerator::generateMap(65, 65, seed);

    const sf::Vector2f mapCenter(static_cast<float>(map.width * TILE_STEP) / 2.f,
                                 static_cast<float>(map.height * TILE_STEP) / 2.f);
    if (!prisoner.moveToNearestFreeSpot(mapCenter, map)) {
        std::cerr << "No free spot found to spawn the prisoner" << std::endl;
    }

    updateCamera();
    followPlayer(sf::Time::Zero, true); // Snap the camera to the player position at the start of the game
    prisonerView.reset(prisoner.getPosition());
    prisoner.setWeapon(0);   // test : indice dans Weapons::ALL, -1 = mains nues
    state = GameState::Playing;
}

void Game::updateCamera() {
    const float width = static_cast<float>(window.getSize().x);
    const float height = std::max(1.f, static_cast<float>(window.getSize().y));

    camera.setSize(CAMERA_VISIBLE_HEIGHT * width / height, CAMERA_VISIBLE_HEIGHT);
}

void Game::followPlayer(const sf::Time dt, const bool snap) {
    const sf::Vector2f target = prisoner.getPosition();
    const sf::Vector2f shake = combat.shakeOffset();

    if (snap) {
        cameraCenter = target;
    } else {
        // Smoothly interpolate the camera position towards the target position
        const float t = 1.f - std::exp(-CAMERA_SMOOTHNESS * dt.asSeconds());
        cameraCenter += (target - cameraCenter) * t;
    }

    const float pixel = camera.getSize().y / std::max(1.f, static_cast<float>(window.getSize().y));
    camera.setCenter(std::round((cameraCenter.x + shake.x) / pixel) * pixel,
                     std::round((cameraCenter.y + shake.y) / pixel) * pixel);
}

void Game::run() {
    sf::Clock clock;

    while (window.isOpen()) {
        sf::Time deltaTime = clock.restart();
        deltaTime = std::min(deltaTime, sf::seconds(0.05f));

        processEvents();
        update(deltaTime);
        render();
    }
}

void Game::openPause() {
    state = GameState::Paused;
    pause.reset();
    resetScreenView();
}

void Game::processEvents() {
    if (state != GameState::Playing) resetScreenView();

    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
            continue;
        }

        if (event.type == sf::Event::Resized) {
            updateCamera();
        }

        if (event.type == sf::Event::LostFocus && state == GameState::Playing) {
            openPause();
            continue;
        }

        switch (state) {
            case GameState::Menu:
                switch (menu.handleEvent(event, window)) {
                    case MenuAction::Play:        startGame(); break;
                    case MenuAction::Multiplayer: break;
                    case MenuAction::Options:     state = GameState::Options; break;
                    case MenuAction::Quit:        window.close(); break;
                    case MenuAction::None:        break;
                }
                break;

            case GameState::Options:
                options.handleEvent(event, window, settings);
                break;

            case GameState::Playing:
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        openPause();
                    }
                    else if (event.key.code == sf::Keyboard::E) {
                        tryOpenDoor();
                    }
                    else if (event.key.code == sf::Keyboard::R) {
                        prisoner.startReload();
                    }
                    else if (event.key.code == sf::Keyboard::Tab) {
                        // test : parcourt toutes les armes puis les mains nues (-1)
                        prisoner.setWeapon((prisoner.getWeapon() + 2) % (static_cast<int>(Weapons::ALL.size()) + 1) - 1);
                    }
                }
                break;

            case GameState::Paused:
                switch (pause.handleEvent(event, window)) {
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
                break;
        }
    }
}

namespace {
    // What Combat needs to know about the weapon sprite
    Combat::Geometry weaponGeometry(const Prisoner& prisoner) {
        Combat::Geometry geometry;

        const WeaponAtlas::Sprite* sprite = WeaponAtlas::find(prisoner.getWeapon());
        const Weapons::Weapon* weapon = prisoner.getWeaponType();
        if (sprite == nullptr || weapon == nullptr) return geometry;

        geometry.forward = WeaponAtlas::reach(*sprite) * WeaponAtlas::UNIT;
        geometry.lateral = sprite->offset.x * WeaponAtlas::UNIT;

        // Only melee and firearms need room (thrown and placed ones stop at the wall)
        const bool needsRoom = weapon->kind == Weapons::WeaponKind::Melee || weapon->kind == Weapons::WeaponKind::Ranged;
        geometry.blocked = needsRoom && WeaponAtlas::isBlocked(*sprite, prisoner.getWallDistance());
        return geometry;
    }
}

void Game::update(sf::Time deltaTime) {
    if (state == GameState::Options && options.back) {
        options.back = false;
        state = optionsFromPause ? GameState::Paused : GameState::Menu;
        optionsFromPause = false;
    }

    if (state == GameState::Playing) {
        playerController.update(prisoner, window, camera);
        prisoner.update(deltaTime, map);
        combat.update(deltaTime, prisoner, map, weaponGeometry(prisoner));
        followPlayer(deltaTime, false); // Smoothly follow the player
        prisonerView.update(deltaTime, prisoner, prisoner.isHidden(map));
        combatView.update(deltaTime);
    }
}


void Game::resetScreenView() {
    const sf::Vector2f size(window.getSize());
    const float scale = size.y / 1200.f; // the menu is designed for a 1200px high screen

    window.setView(sf::View(sf::FloatRect(0.f, 0.f, size.x / scale, size.y / scale)));
}

void Game::drawWorld() {
    window.setView(camera);

    mapView.drawGround(window, map);
    combatView.drawGround(window, combat, prisonerView.getWeaponTexture(), prisonerView.getWeaponTexelScale());
    prisonerView.draw(window, prisoner, settings.character);
    combatView.drawAir(window, combat, prisonerView.getWeaponTexture(), prisonerView.getWeaponTexelScale());
    mapView.drawOverlay(window, map);
    fogView.draw(window, prisoner.getPosition());
}

// Test HUD : weapon, ammo and controls
void Game::drawHud() {
    resetScreenView();
    const sf::Vector2f c = windowCenter(window);
    const float bottom = c.y + 600.f;

    const Weapons::Weapon* weapon = prisoner.getWeaponType();
    drawText(window, font, weapon != nullptr ? weapon->name : "Mains nues", 34, c.x, bottom - 100.f, PARCHMENT, 4.f);

    if (weapon != nullptr && weapon->magazine > 0) {
        const std::string ammo = prisoner.isReloading()
            ? "Rechargement..."
            : std::to_string(prisoner.getAmmo()) + " / " + std::to_string(weapon->magazine);
        drawText(window, font, ammo, 30, c.x, bottom - 60.f, prisoner.isReloading() ? WALL_LIGHT : PARCHMENT, 3.f);
    }

    drawText(window, font, "Clic gauche : attaquer   R : recharger   Tab : arme suivante   E : porte",
             20, c.x, bottom - 24.f, PARCHMENT, 2.f);
}

void Game::render() {
    window.clear(sf::Color(30, 30, 30));

    switch (state) {
        case GameState::Menu:
            resetScreenView();
            menu.draw(window, font);
            break;

        case GameState::Playing:
            drawWorld();
            drawHud();
            break;

        case GameState::Paused:
            drawWorld();
            resetScreenView(); // The pause menu is laid out like the other menus
            pause.draw(window, font);
            break;

        case GameState::Options:
            if (optionsFromPause) {
                drawWorld();
                resetScreenView();
                options.draw(window, font, settings, true);
            } else {
                resetScreenView();
                options.draw(window, font, settings);
            }
            break;
    }

    drawBrightnessVeil(window, settings.brightness);

    // Hand cursor while the mouse is over a button
    if (buttonHovered != handCursorShown) {
        handCursorShown = buttonHovered;
        window.setMouseCursor(handCursorShown ? handCursor : arrowCursor);
    }
    buttonHovered = false;

    window.display();
}

namespace {
    constexpr float DOOR_REACH = TILE_STEP * 1.2f;

    bool sameTexture(const GameMap::Tile& a, const GameMap::Tile& b) {
        return a.texture.col == b.texture.col && a.texture.row == b.texture.row;
    }
}

void Game::tryOpenDoor() {
    const sf::Vector2f pos = prisoner.getPosition();

    const int px = static_cast<int>(std::floor(pos.x / TILE_STEP));
    const int py = static_cast<int>(std::floor(pos.y / TILE_STEP));

    GameMap::Tile* door = nullptr;
    int doorX = 0, doorY = 0;
    float bestDistance = DOOR_REACH * DOOR_REACH;

    for (int y = py - 1; y <= py + 1; ++y) {
        for (int x = px - 1; x <= px + 1; ++x) {
            if (x < 0 || y < 0 || x >= map.width || y >= map.height) continue;

            for (GameMap::Tile& tile : map.cells[y][x].layers) {
                if (!sameTexture(tile, Tiles::WALL_DOORWAY_CLOSE) &&
                    !sameTexture(tile, Tiles::WALL_DOORWAY_OPEN)) continue;

                const float dx = static_cast<float>(x * TILE_STEP) + TILE_SIZE / 2.f - pos.x;
                const float dy = static_cast<float>(y * TILE_STEP) + TILE_SIZE / 2.f - pos.y;
                const float distance = dx * dx + dy * dy;

                if (distance < bestDistance) {
                    bestDistance = distance;
                    door = &tile;
                    doorX = x;
                    doorY = y;
                }
            }
        }
    }

    if (door == nullptr) return;

    if (sameTexture(*door, Tiles::WALL_DOORWAY_OPEN)) {
        if (doorX == px && doorY == py) return;
        door->texture = Tiles::WALL_DOORWAY_CLOSE.texture;
    } else {
        door->texture = Tiles::WALL_DOORWAY_OPEN.texture;
    }

    MapGenerator::buildCellCollision(map, doorX, doorY);
}