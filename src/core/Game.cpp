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

    // Icon of the window and of the taskbar (the icon of the .exe file is set in CMakeLists.txt)
    sf::Image icon;
    if (icon.loadFromFile("assets/textures/icon.png")) {
        window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
    } else {
        std::cerr << "Cannot load assets/textures/icon.png" << std::endl;
    }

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

    prisoner = Prisoner({0.f, 0.f});   // new prisoner: full health


    const sf::Vector2f mapCenter(static_cast<float>(map.width * TILE_STEP) / 2.f,
                                 static_cast<float>(map.height * TILE_STEP) / 2.f);
    const GameMap::SpawnPoint& spawn = map.spawns[0];
    const sf::Vector2f spawnPos(static_cast<float>(spawn.x * TILE_STEP) + TILE_SIZE / 2.f,
                                static_cast<float>(spawn.y * TILE_STEP) + TILE_SIZE / 2.f);
    if (!prisoner.moveToNearestFreeSpot(spawnPos, map)) {
        std::cerr << "No free spot found to spawn the prisoner" << std::endl;
    }

    spawnGuards(mapCenter, seed);

    updateCamera();
    followPlayer(sf::Time::Zero, true); // Snap the camera to the player position at the start of the game
    prisonerView.reset(prisoner.getPosition());
    prisoner.setWeapon(-1);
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

namespace {
    void detectDevice(const sf::Event& event, bool& usingPad) {
        if (event.type == sf::Event::JoystickButtonPressed) usingPad = true;

        if (event.type == sf::Event::JoystickMoved && std::abs(event.joystickMove.position) > 50.f &&
            event.joystickMove.axis != sf::Joystick::Z && event.joystickMove.axis != sf::Joystick::R) {
            usingPad = true;
        }

        if (event.type == sf::Event::KeyPressed || event.type == sf::Event::MouseButtonPressed ||
            event.type == sf::Event::MouseMoved) {
            usingPad = false;
        }
    }

    void padToKeyboard(sf::Event& event, const bool playing) {
        sf::Keyboard::Key key = sf::Keyboard::Unknown;

        if (event.type == sf::Event::JoystickButtonPressed) {
            const unsigned int button = event.joystickButton.button;

            if ((button == 0 || button == 1) && playing) key = sf::Keyboard::E;
            if (button == 0 && !playing) key = sf::Keyboard::Enter;
            if (button == 1 && !playing) key = sf::Keyboard::Escape;
            if (button == 2 && playing)  key = sf::Keyboard::R;
            if (button == 7)             key = sf::Keyboard::Escape;
        }

        if (event.type == sf::Event::JoystickMoved) {
            const sf::Joystick::Axis axis = event.joystickMove.axis;
            const float position = event.joystickMove.position;

            // Directional pad
            if (axis == sf::Joystick::PovY) {
                if (position > 50.f)  key = sf::Keyboard::Up;
                if (position < -50.f) key = sf::Keyboard::Down;
            }
            if (axis == sf::Joystick::PovX) {
                if (position > 50.f)  key = sf::Keyboard::Right;
                if (position < -50.f) key = sf::Keyboard::Left;
            }

            // Left joystick
            if (axis == sf::Joystick::X || axis == sf::Joystick::Y) {
                static bool heldX = false;
                static bool heldY = false;
                bool& held = axis == sf::Joystick::X ? heldX : heldY;

                if (std::abs(position) < 30.f) held = false;
                else if (std::abs(position) > 60.f && !held) {
                    held = true;
                    if (axis == sf::Joystick::X) key = position > 0.f ? sf::Keyboard::Right : sf::Keyboard::Left;
                    else                         key = position > 0.f ? sf::Keyboard::Down : sf::Keyboard::Up;
                }
            }
        }

        if (key == sf::Keyboard::Unknown) return;

        event.type = sf::Event::KeyPressed;
        event.key.code = key;
    }
}

void Game::processEvents() {
    if (state != GameState::Playing) resetScreenView();

    sf::Event event;
    while (window.pollEvent(event)) {
        detectDevice(event, usingPad);
        padToKeyboard(event, state == GameState::Playing);

        if (event.type == sf::Event::KeyPressed) options.showSelection = true;
        if (event.type == sf::Event::MouseMoved || event.type == sf::Event::MouseButtonPressed) options.showSelection = false;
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
                        if (!tryOpenChest()) tryOpenDoor();
                    }
                    else if (event.key.code == sf::Keyboard::R) {
                        prisoner.startReload();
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
            case GameState::Defeat:
            case GameState::Victory:
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Enter) {
                        startGame();
                    }
                    else if (event.key.code == sf::Keyboard::Escape) {
                        state = GameState::Menu;
                    }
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

    constexpr int GUARD_COUNT = 3;
    constexpr float GUARD_SPAWN_DISTANCE = 8.f * TILE_STEP;   // distance between the player and the guards at the start

    float length(const sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

    // Two characters must not overlap: we push them away from each other
    void separate(Prisoner& a, Prisoner& b, const Map& map) {
        const sf::Vector2f d = b.getPosition() - a.getPosition();
        const float distance = length(d);
        const float minDistance = Prisoner::getRadius() * 2.f;
        if (distance >= minDistance) return;   // they don't touch

        const sf::Vector2f normal = distance > 0.001f ? d / distance : sf::Vector2f(1.f, 0.f);
        const float overlap = minDistance - distance;

        const sf::Vector2f moved = a.pushBy(-normal * (overlap / 2.f), map);
        b.pushBy(normal * (overlap - length(moved)), map);   // b does what a could not do (a against a wall)
    }

    // Is the target inside the blow? (in reach and in the angle of the swing)
    bool meleeTouches(const Combat::MeleeHit& hit, const Prisoner& target) {
        const sf::Vector2f toTarget = target.getPosition() - hit.origin;
        const float distance = length(toTarget);
        if (distance > hit.reach + Prisoner::getRadius()) return false;   // too far
        if (distance < 1.f) return true;

        constexpr float DEG_TO_RAD = 3.14159265f / 180.f;
        const float halfArc = std::max(hit.arc, 30.f) / 2.f;   // a stab (arc 0) still covers 30 degrees
        const sf::Vector2f direction = toTarget / distance;
        return direction.x * hit.direction.x + direction.y * hit.direction.y >= std::cos(halfArc * DEG_TO_RAD);
    }

    // Damage done this frame to the target by the blows and explosions of a Combat
    float areaDamage(const Combat& combat, const Prisoner& target) {
        float damage = 0.f;
        for (const Combat::MeleeHit& hit : combat.meleeHits()) {
            if (meleeTouches(hit, target)) damage += hit.damage;
        }
        for (const Combat::Blast& blast : combat.blasts()) {
            if (length(target.getPosition() - blast.position) < blast.radius + Prisoner::getRadius()) damage += blast.damage;
        }
        return damage;
    }

    // Damage done this frame by a Combat to its own owner
    float ownerDamage(const Combat& combat, const Prisoner& owner) {
        float damage = 0.f;
        for (const Combat::Blast& blast : combat.blasts()) {
            if (!blast.hurtsOwner) continue;
            if (length(owner.getPosition() - blast.position) < blast.radius + Prisoner::getRadius()) damage += blast.damage;
        }
        return damage;
    }
}

// The guards appear on a circle around `around`
void Game::spawnGuards(const sf::Vector2f around, const int seed) {
    guards.clear();
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> randomAngle(0.f, 6.2832f);

    for (int i = 0; i < GUARD_COUNT; ++i) {
        Guard guard{Bot(static_cast<unsigned int>(seed) + i + 1), PrisonerView("assets/textures/bot.png"), Combat()};

        const float angle = randomAngle(rng);
        const sf::Vector2f spot = around + sf::Vector2f(std::cos(angle), std::sin(angle)) * GUARD_SPAWN_DISTANCE;
        guard.bot.getBody().moveToNearestFreeSpot(spot, map);
        guard.view.reset(guard.bot.getBody().getPosition());

        guards.push_back(guard);
    }
}

// A guard that is hit loses health and knows where the shot comes from
void Game::hurtGuard(Guard& guard, const float damage) {
    if (damage <= 0.f) return;
    guard.bot.getBody().takeDamage(damage);
    guard.bot.alert(prisoner.getPosition());
}

void Game::updateGuards(const sf::Time deltaTime) {
    // 1. Each guard thinks, moves and shoots
    for (Guard& guard : guards) {
        Prisoner& body = guard.bot.getBody();
        const bool smoke = combat.smokeBetween(body.getPosition(), prisoner.getPosition());
        guard.bot.update(deltaTime, prisoner, map, smoke);
        guard.combat.update(deltaTime, body, map, weaponGeometry(body));
        guard.view.update(deltaTime, body, body.isHidden(map));
    }

    // Mines: they also explode under the enemies of their owner
    for (Guard& guard : guards) {
        combat.triggerMines(guard.bot.getBody().getPosition());
        guard.combat.triggerMines(prisoner.getPosition());
    }

    // 2. Bullets that touch someone: player -> guards, guards -> player
    for (Guard& guard : guards) {
        hurtGuard(guard, combat.hitCharacter(guard.bot.getBody().getPosition(), Prisoner::getRadius()));
        prisoner.takeDamage(guard.combat.hitCharacter(prisoner.getPosition(), Prisoner::getRadius()));
    }

    // 3. Melee blows and explosions of this frame (after 2: a rocket that hits someone explodes in 2)
    for (Guard& guard : guards) {
        hurtGuard(guard, areaDamage(combat, guard.bot.getBody()));
        prisoner.takeDamage(areaDamage(guard.combat, prisoner));
    }

    // A mine also hurts the one who placed it
    prisoner.takeDamage(ownerDamage(combat, prisoner));

    // 4. Nobody overlaps: player <-> guards, then guards <-> guards
    for (std::size_t i = 0; i < guards.size(); ++i) {
        separate(prisoner, guards[i].bot.getBody(), map);
        for (std::size_t j = i + 1; j < guards.size(); ++j) {
            separate(guards[i].bot.getBody(), guards[j].bot.getBody(), map);
        }
    }

    // 5. Dead guards disappear
    guards.erase(std::remove_if(guards.begin(), guards.end(),
                                [](const Guard& guard) { return guard.bot.getBody().isDead(); }),
                 guards.end());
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
        updateGuards(deltaTime);

        if (prisoner.isDead()) {   // dead: back to the menu
            state = GameState::Defeat;
            resetScreenView();
            return;
        }

        if (guards.empty()) {
            state = GameState::Victory;
            resetScreenView();
            return;
        }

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
    const sf::Texture& weapons = prisonerView.getWeaponTexture();
    const float texelScale = prisonerView.getWeaponTexelScale();

    // Below the characters (scorch marks, mines...), then the characters, then above them (bullets, explosions...)
    combatView.drawGround(window, combat, weapons, texelScale);
    for (const Guard& guard : guards) combatView.drawGround(window, guard.combat, weapons, texelScale);

    for (const Guard& guard : guards) guard.view.draw(window, guard.bot.getBody(), 0);
    for (const Guard& guard : guards) drawGuardHealth(guard);
    prisonerView.draw(window, prisoner, settings.character);

    combatView.drawAir(window, combat, weapons, texelScale);
    for (const Guard& guard : guards) combatView.drawAir(window, guard.combat, weapons, texelScale);
    mapView.drawOverlay(window, map);
    fogView.draw(window, prisoner.getPosition());
}

// Small health bar above a guard, only once he is hurt
void Game::drawGuardHealth(const Guard& guard) {
    const Prisoner& body = guard.bot.getBody();
    if (body.getHealth() >= Prisoner::MAX_HEALTH) return;

    constexpr float WIDTH = 70.f;
    constexpr float HEIGHT = 9.f;
    const sf::Vector2f position = body.getPosition();
    const float y = position.y - Prisoner::getRadius() - 30.f;   // above his head

    drawHealthBar(window, position.x - WIDTH / 2.f, y, WIDTH, HEIGHT, body.getHealth() / Prisoner::MAX_HEALTH);
}

// Test HUD : weapon, ammo and controls
void Game::drawHud() {
    resetScreenView();
    const sf::Vector2f c = windowCenter(window);
    const float bottom = c.y + 600.f;

    // Health bar, with "75 / 100" written on it
    constexpr float BAR_WIDTH = 400.f;
    constexpr float BAR_HEIGHT = 28.f;
    const float barY = bottom - 155.f;
    drawHealthBar(window, c.x - BAR_WIDTH / 2.f, barY, BAR_WIDTH, BAR_HEIGHT, prisoner.getHealth() / Prisoner::MAX_HEALTH);

    const std::string health = std::to_string(static_cast<int>(std::ceil(prisoner.getHealth()))) + " / " +
                               std::to_string(static_cast<int>(Prisoner::MAX_HEALTH));
    drawText(window, font, health, 22, c.x, barY + BAR_HEIGHT / 2.f, PARCHMENT, 2.f);

    const Weapons::Weapon* weapon = prisoner.getWeaponType();
    drawText(window, font, weapon != nullptr ? weapon->name : "Mains nues", 34, c.x, bottom - 100.f, PARCHMENT, 4.f);

    if (weapon != nullptr && weapon->magazine > 0) {
        const std::string ammo = prisoner.isReloading()
            ? "Rechargement..."
            : std::to_string(prisoner.getAmmo()) + " / " + std::to_string(weapon->magazine);
        drawText(window, font, ammo, 30, c.x, bottom - 60.f, prisoner.isReloading() ? WALL_LIGHT : PARCHMENT, 3.f);
    }

    const std::string controls = usingPad
        ? "RT : attaquer   X : recharger   A / B : ouvrir porte / coffre"
        : "Clic gauche : attaquer   R : recharger   E : ouvrir porte / coffre";
    drawText(window, font, controls,
             20, c.x, bottom - 24.f, PARCHMENT, 2.f);
}

void Game::drawVictory() {
    resetScreenView();
    drawDim(window);

    const sf::Vector2f c = windowCenter(window);
    drawText(window, font, "Victoire !", 90, c.x, c.y - 80.f, WALL_LIGHT, 5.f);
    drawText(window, font, "Tu as éliminé tous les gardes", 36, c.x, c.y + 10.f, PARCHMENT, 3.f);
    drawText(window, font, usingPad ? "A : rejouer   B : menu" : "Entrée : rejouer   Échap : menu", 28, c.x, c.y + 80.f, PARCHMENT, 2.f);
}


void Game::drawDefeat() {
    resetScreenView();
    drawDim(window);

    const sf::Vector2f c = windowCenter(window);
    drawText(window, font, "Défaite", 90, c.x, c.y - 80.f, HEALTH_LOW, 5.f);
    drawText(window, font, "Tu n'as pas survécu", 36, c.x, c.y + 10.f, PARCHMENT, 3.f);
    drawText(window, font, usingPad ? "A : rejouer   B : menu" : "Entrée : rejouer   Échap : menu", 28, c.x, c.y + 80.f, PARCHMENT, 2.f);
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

        case GameState::Victory:
            drawWorld();
            drawVictory();
            break;
        case GameState::Defeat:
            drawWorld();
            drawDefeat();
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
    constexpr float CHEST_REACH = TILE_STEP * 1.2f;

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

bool Game::tryOpenChest() {
    const sf::Vector2f pos = prisoner.getPosition();

    // Le coffre fermé le plus proche
    GameMap::Chest* nearest = nullptr;
    float bestDistance = CHEST_REACH * CHEST_REACH;

    for (GameMap::Chest& chest : map.chests) {
        if (chest.opened) continue;

        // Centre du coffre en pixels
        const float chestX = static_cast<float>(chest.x * TILE_STEP) + TILE_SIZE / 2.f;
        const float chestY = static_cast<float>(chest.y * TILE_STEP) + TILE_SIZE / 2.f;

        const float dx = chestX - pos.x;
        const float dy = chestY - pos.y;
        const float distance = dx * dx + dy * dy;

        if (distance < bestDistance) {
            bestDistance = distance;
            nearest = &chest;
        }
    }

    if (nearest == nullptr) return false;

    // Changer l'image : fermé -> ouvert
    for (GameMap::Tile& tile : map.cells[nearest->y][nearest->x].layers) {
        if (sameTexture(tile, Tiles::OBJECT_CLOSED_CHEST)) {
            tile.texture = Tiles::OBJECT_OPEN_CHEST.texture;
        }
    }

    // Prendre l'arme (indice dans Weapons::ALL)
    nearest->opened = true;
    prisoner.setWeapon(nearest->weapon);

    // Collision du coffre ouvert
    MapGenerator::buildCellCollision(map, nearest->x, nearest->y);

    return true;
}
