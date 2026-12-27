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

    prisoner = Player({0.f, 0.f});   // new prisoner: full health


    const GameMap::SpawnPoint& spawn = map.spawns[0];
    const sf::Vector2f spawnPos(static_cast<float>(spawn.x * TILE_STEP) + TILE_SIZE / 2.f,
                                static_cast<float>(spawn.y * TILE_STEP) + TILE_SIZE / 2.f);
    if (!prisoner.moveToNearestFreeSpot(spawnPos, map)) {
        std::cerr << "No free spot found to spawn the prisoner" << std::endl;
    }

    spawnOpponents(seed);
    spawnWardens(seed);
    periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;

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
                        if (!openChestNear(prisoner)) tryOpenDoor();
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
    Combat::Geometry weaponGeometry(const Character& prisoner) {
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

    constexpr int OPPONENT_COUNT = 3;                              // the 3 other prisoners
    constexpr int WARDEN_COUNT = 5;
    constexpr float WARDEN_MIN_DISTANCE = 10.f * TILE_STEP;        // no warden right next to the player at the start

    sf::Vector2f chestCenter(const GameMap::Chest& chest) {
        return {static_cast<float>(chest.x * TILE_STEP) + TILE_SIZE / 2.f,
                static_cast<float>(chest.y * TILE_STEP) + TILE_SIZE / 2.f};
    }

    sf::Vector2f spawnPosition(const GameMap::SpawnPoint& spawn) {
        return {static_cast<float>(spawn.x * TILE_STEP) + TILE_SIZE / 2.f,
                static_cast<float>(spawn.y * TILE_STEP) + TILE_SIZE / 2.f};
    }

    float length(const sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

    // Two characters must not overlap: we push them away from each other
    void separate(Character& a, Character& b, const Map& map) {
        const sf::Vector2f d = b.getPosition() - a.getPosition();
        const float distance = length(d);
        const float minDistance = Character::getRadius() * 2.f;
        if (distance >= minDistance) return;   // they don't touch

        const sf::Vector2f normal = distance > 0.001f ? d / distance : sf::Vector2f(1.f, 0.f);
        const float overlap = minDistance - distance;

        const sf::Vector2f moved = a.pushBy(-normal * (overlap / 2.f), map);
        b.pushBy(normal * (overlap - length(moved)), map);   // b does what a could not do (a against a wall)
    }

    // Is the target inside the blow? (in reach and in the angle of the swing)
    bool meleeTouches(const Combat::MeleeHit& hit, const Character& target) {
        const sf::Vector2f toTarget = target.getPosition() - hit.origin;
        const float distance = length(toTarget);
        if (distance > hit.reach + Character::getRadius()) return false;   // too far
        if (distance < 1.f) return true;

        constexpr float DEG_TO_RAD = 3.14159265f / 180.f;
        const float halfArc = std::max(hit.arc, 30.f) / 2.f;   // a stab (arc 0) still covers 30 degrees
        const sf::Vector2f direction = toTarget / distance;
        return direction.x * hit.direction.x + direction.y * hit.direction.y >= std::cos(halfArc * DEG_TO_RAD);
    }

    // Damage done this frame to the target by the blows and explosions of a Combat
    float areaDamage(const Combat& combat, const Character& target) {
        float damage = 0.f;
        for (const Combat::MeleeHit& hit : combat.meleeHits()) {
            if (meleeTouches(hit, target)) damage += hit.damage;
        }
        for (const Combat::Blast& blast : combat.blasts()) {
            if (length(target.getPosition() - blast.position) < blast.radius + Character::getRadius()) damage += blast.damage;
        }
        return damage;
    }

    // Damage done this frame by a Combat to its own owner
    float ownerDamage(const Combat& combat, const Character& owner) {
        float damage = 0.f;
        for (const Combat::Blast& blast : combat.blasts()) {
            if (!blast.hurtsOwner) continue;
            if (length(owner.getPosition() - blast.position) < blast.radius + Character::getRadius()) damage += blast.damage;
        }
        return damage;
    }
}

// The opponents are dropped in the other corners of the map (the player has the first one)
void Game::spawnOpponents(const int seed) {
    opponents.clear();

    for (int i = 0; i < OPPONENT_COUNT; ++i) {
        Opponent opponent{Bot(static_cast<unsigned int>(seed) + i + 1, static_cast<BotType>(i % 3)), PrisonerView(), Combat(),
                          (settings.character + 1 + i) % 4};   // a skin different from the player's

        const GameMap::SpawnPoint& spawn = map.spawns[(i + 1) % map.spawns.size()];
        opponent.bot.moveToNearestFreeSpot(spawnPosition(spawn), map);
        opponent.view.reset(opponent.bot.getPosition());

        opponents.push_back(opponent);
    }
}

// The wardens start on random path cells, not too close to the player
void Game::spawnWardens(const int seed) {
    wardens.clear();
    std::mt19937 rng(static_cast<unsigned int>(seed) * 7u);

    // All the path cells far enough from the player
    std::vector<sf::Vector2i> pathCells;
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            const sf::Vector2f center(static_cast<float>(x * TILE_STEP) + TILE_SIZE / 2.f,
                                      static_cast<float>(y * TILE_STEP) + TILE_SIZE / 2.f);
            const bool farFromPlayer = length(center - prisoner.getPosition()) > WARDEN_MIN_DISTANCE;
            if (Guardian::isPathCell(map, x, y) && farFromPlayer && Character::canStandAt(center, map)) {
                pathCells.push_back({x, y});
            }
        }
    }
    if (pathCells.empty()) return;

    // We mix them and take the first ones: a random cell for each warden
    std::shuffle(pathCells.begin(), pathCells.end(), rng);
    for (int i = 0; i < WARDEN_COUNT && i < static_cast<int>(pathCells.size()); ++i) {
        WardenUnit unit{Guardian(pathCells[i], rng()), PrisonerView("assets/textures/warden.png")};
        unit.view.reset(unit.warden.getPosition());
        wardens.push_back(unit);
    }
}

// Reveal rules:
// - a warden who sees a prisoner reveals him for REVEAL_DURATION, then can't spot him again for SPOT_COOLDOWN
// - every PERIODIC_REVEAL_INTERVAL, everybody is revealed
// - the opponents run to where somebody was revealed
void Game::updateWardens(const sf::Time deltaTime) {
    for (WardenUnit& unit : wardens) {
        unit.warden.update(deltaTime, map);
        unit.view.update(deltaTime, unit.warden, false);

        if (prisoner.canBeSpotted() && unit.warden.detectPrisoner(prisoner, map)) prisoner.spot();
        for (Opponent& opponent : opponents) {
            Character& body = opponent.bot;
            if (body.canBeSpotted() && unit.warden.detectPrisoner(body, map)) body.spot();
        }
    }

    periodicRevealTimer -= deltaTime.asSeconds();
    if (periodicRevealTimer <= 0.f) {
        periodicRevealTimer = PERIODIC_REVEAL_INTERVAL;
        prisoner.reveal();
        for (Opponent& opponent : opponents) opponent.bot.reveal();
    }

    // Chasser: when somebody has just been revealed, each opponent runs to the closest one
    // (to where he is now, not where he will be: no cheating)
    const std::vector<Fighter> everybody = fighters();
    for (Opponent& hunter : opponents) {
        const Character& body = hunter.bot;
        const Character* closest = nullptr;
        for (const Fighter& other : everybody) {
            if (other.body == &body || !other.body->justRevealed()) continue;
            if (closest == nullptr || length(other.body->getPosition() - body.getPosition()) < length(closest->getPosition() - body.getPosition())) {
                closest = other.body;
            }
        }
        if (closest != nullptr) hunter.bot.hunt(closest->getPosition(), map);
    }

    // The wardens are bodies too: nobody walks through them
    for (WardenUnit& unit : wardens) {
        separate(prisoner, unit.warden, map);
        for (Opponent& opponent : opponents) separate(opponent.bot, unit.warden, map);
    }
}

// What the opponents do when they are not fighting: Éviter (the wardens) and Explorer (the chests)
void Game::updateBotGoals() {
    for (Opponent& opponent : opponents) {
        Character& body = opponent.bot;

        // Éviter: a warden is about to see him (his cone + a 200 px margin) -> he moves away
        for (const WardenUnit& unit : wardens) {
            if (unit.warden.looksAt(body.getPosition(), Guardian::VIEW_RANGE + 200.f, map)) {
                opponent.bot.avoid(unit.warden.getPosition());
            }
        }

        // Explorer: nothing to do -> he walks to the closest closed chest
        if (opponent.bot.isIdle()) {
            const GameMap::Chest* closest = nullptr;
            float bestDistance = 0.f;
            for (const GameMap::Chest& chest : map.chests) {
                if (chest.opened) continue;
                const float distance = length(chestCenter(chest) - body.getPosition());
                if (closest == nullptr || distance < bestDistance) {
                    closest = &chest;
                    bestDistance = distance;
                }
            }
            if (closest != nullptr) opponent.bot.explore(chestCenter(*closest), map);
        }

        // Next to a closed chest: he opens it and takes the weapon
        openChestNear(body);
    }
}

// Everybody who fights: the player first, then the opponents
std::vector<Fighter> Game::fighters() {
    std::vector<Fighter> everybody = {{&prisoner, &combat, nullptr}};
    for (Opponent& opponent : opponents) everybody.push_back({&opponent.bot, &opponent.combat, &opponent});
    return everybody;
}

// Chacun pour soi: an opponent fights the closest enemy he sees (the player or another opponent).
// If he sees nobody, the closest enemy.
const Character& Game::chooseTarget(const Opponent& self, const std::vector<Fighter>& everybody) const {
    const Character& body = self.bot;
    const Character* closestSeen = nullptr;
    const Character* closest = nullptr;

    for (const Fighter& other : everybody) {
        if (other.body == &body) continue;   // not himself
        const float distance = length(other.body->getPosition() - body.getPosition());

        if (closest == nullptr || distance < length(closest->getPosition() - body.getPosition())) closest = other.body;

        const bool seen = self.bot.sees(*other.body, map, smokeBetween(body.getPosition(), other.body->getPosition(), everybody));
        if (seen && (closestSeen == nullptr || distance < length(closestSeen->getPosition() - body.getPosition()))) {
            closestSeen = other.body;
        }
    }
    return closestSeen != nullptr ? *closestSeen : *closest;
}

// Is there smoke (thrown by anybody) between these two points?
bool Game::smokeBetween(const sf::Vector2f from, const sf::Vector2f to, const std::vector<Fighter>& everybody) const {
    for (const Fighter& fighter : everybody) {
        if (fighter.combat->smokeBetween(from, to)) return true;
    }
    return false;
}

// Somebody is hit: he loses health, and an opponent knows where the shot comes from
void Game::hurt(const Fighter& victim, const float damage, const Fighter& attacker) {
    if (damage <= 0.f) return;
    victim.body->takeDamage(damage);
    if (victim.opponent != nullptr) victim.opponent->bot.alert(attacker.body->getPosition());
}

void Game::updateOpponents(const sf::Time deltaTime) {
    std::vector<Fighter> everybody = fighters();

    // 1. Each opponent chooses his enemy, thinks, moves and shoots
    for (Opponent& opponent : opponents) {
        Character& body = opponent.bot;
        const Character& target = chooseTarget(opponent, everybody);
        const bool smoke = smokeBetween(body.getPosition(), target.getPosition(), everybody);

        opponent.bot.setTarget(target, smoke);
        opponent.bot.update(deltaTime, map);
        opponent.combat.update(deltaTime, body, map, weaponGeometry(body));
        opponent.view.update(deltaTime, body, body.isHidden(map));
    }

    // 2. Mines explode under the enemies of their owner
    for (Fighter& owner : everybody) {
        for (Fighter& other : everybody) {
            if (other.body != owner.body) owner.combat->triggerMines(other.body->getPosition());
        }
    }

    // 3. Bullets that touch someone: everybody against everybody, never yourself
    for (Fighter& victim : everybody) {
        for (Fighter& attacker : everybody) {
            if (attacker.body == victim.body) continue;
            hurt(victim, attacker.combat->hitCharacter(victim.body->getPosition(), Character::getRadius()), attacker);
        }
    }

    // 4. Melee blows and explosions of this frame (after 3: a rocket that hits someone explodes in 3)
    for (Fighter& victim : everybody) {
        for (Fighter& attacker : everybody) {
            if (attacker.body == victim.body) continue;
            hurt(victim, areaDamage(*attacker.combat, *victim.body), attacker);
        }
        victim.body->takeDamage(ownerDamage(*victim.combat, *victim.body));   // his own mine hurts him too
    }

    // 5. Nobody overlaps
    for (std::size_t i = 0; i < everybody.size(); ++i) {
        for (std::size_t j = i + 1; j < everybody.size(); ++j) {
            separate(*everybody[i].body, *everybody[j].body, map);
        }
    }

    // 6. Dead opponents disappear (after this, `everybody` points to old places: we don't use it any more)
    opponents.erase(std::remove_if(opponents.begin(), opponents.end(),
                                [](const Opponent& opponent) { return !opponent.bot.isAlive(); }),
                 opponents.end());
}


void Game::update(sf::Time deltaTime) {
    if (state == GameState::Options && options.back) {
        options.back = false;
        state = optionsFromPause ? GameState::Paused : GameState::Menu;
        optionsFromPause = false;
    }

    if (state == GameState::Playing) {
        prisoner.handleInput(playerController, window, camera);
        prisoner.update(deltaTime, map);
        combat.update(deltaTime, prisoner, map, weaponGeometry(prisoner));
        updateOpponents(deltaTime);
        updateWardens(deltaTime);
        updateBotGoals();

        if (!prisoner.isAlive()) {   // dead: back to the menu
            state = GameState::Defeat;
            resetScreenView();
            return;
        }

        if (opponents.empty()) {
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
    for (const WardenUnit& unit : wardens) drawVisionCone(unit.warden);

    const sf::Texture& weapons = prisonerView.getWeaponTexture();
    const float texelScale = prisonerView.getWeaponTexelScale();

    // Below the characters (scorch marks, mines...), then the characters, then above them (bullets, explosions...)
    combatView.drawGround(window, combat, weapons, texelScale);
    for (const Opponent& opponent : opponents) combatView.drawGround(window, opponent.combat, weapons, texelScale);

    for (const WardenUnit& unit : wardens) unit.view.draw(window, unit.warden, 0);
    for (const Opponent& opponent : opponents) opponent.view.draw(window, opponent.bot, opponent.skin);
    for (const Opponent& opponent : opponents) drawOpponentHealth(opponent);
    prisonerView.draw(window, prisoner, settings.character);

    combatView.drawAir(window, combat, weapons, texelScale);
    for (const Opponent& opponent : opponents) combatView.drawAir(window, opponent.combat, weapons, texelScale);
    mapView.drawOverlay(window, map);
    fogView.draw(window, prisoner.getPosition());

    // Drawn after the fog: a revealed position is seen by everyone, even through walls
    if (prisoner.isRevealed()) drawRevealMarker(prisoner);
    for (const Opponent& opponent : opponents) {
        if (opponent.bot.isRevealed()) drawRevealMarker(opponent.bot);
    }
}

// What the warden sees: a fan of rays, each one stopped by the first wall
void Game::drawVisionCone(const Guardian& warden) {
    constexpr int RAYS = 24;
    constexpr float DEG_TO_RAD = 3.14159265f / 180.f;
    const sf::Color color(230, 70, 50, 55);   // transparent red

    const sf::Vector2f eye = warden.getPosition();
    const sf::Vector2f facing = warden.getFacing();
    const float facingAngle = std::atan2(facing.y, facing.x);

    sf::VertexArray cone(sf::TriangleFan);
    cone.append(sf::Vertex(eye, color));
    for (int i = 0; i <= RAYS; ++i) {
        const float angle = facingAngle + (static_cast<float>(i) / RAYS - 0.5f) * Guardian::VIEW_ANGLE * DEG_TO_RAD;
        const sf::Vector2f ray(std::cos(angle), std::sin(angle));
        const float reach = Character::castRay(eye, ray, Guardian::VIEW_RANGE, map);
        cone.append(sf::Vertex(eye + ray * reach, color));
    }
    window.draw(cone);
}

// Red ring around a revealed prisoner
void Game::drawRevealMarker(const Character& target) {
    const float radius = Character::getRadius() + 18.f;

    sf::CircleShape ring(radius);
    ring.setOrigin(radius, radius);   // the circle is centered on the prisoner
    ring.setPosition(target.getPosition());
    ring.setFillColor(sf::Color(220, 40, 40, 60));
    ring.setOutlineColor(sf::Color(230, 40, 40));
    ring.setOutlineThickness(6.f);
    window.draw(ring);
}

// A revealed opponent outside of the screen: a red arrow around the middle of the screen points to him
void Game::drawOffscreenArrow(const Character& target) {
    const sf::Vector2f toTarget = target.getPosition() - prisoner.getPosition();
    const float distance = length(toTarget);
    if (distance < CAMERA_VISIBLE_HEIGHT / 2.f) return;   // close enough to be seen on the screen

    const sf::Vector2f direction = toTarget / distance;
    const sf::Vector2f tip = windowCenter(window) + direction * 330.f;   // 330 px from the middle, towards him

    sf::ConvexShape arrow(3);   // a triangle that points to the right...
    arrow.setPoint(0, {22.f, 0.f});
    arrow.setPoint(1, {-14.f, -16.f});
    arrow.setPoint(2, {-14.f, 16.f});
    arrow.setPosition(tip);
    arrow.setRotation(std::atan2(direction.y, direction.x) * 180.f / 3.14159265f);   // ...turned towards him
    arrow.setFillColor(sf::Color(230, 40, 40));
    arrow.setOutlineColor(INK);
    arrow.setOutlineThickness(3.f);
    window.draw(arrow);
}

// Small health bar above a opponent, only once he is hurt
void Game::drawOpponentHealth(const Opponent& opponent) {
    const Character& body = opponent.bot;
    if (body.getHealth() >= Character::MAX_HEALTH) return;

    constexpr float WIDTH = 70.f;
    constexpr float HEIGHT = 9.f;
    const sf::Vector2f position = body.getPosition();
    const float y = position.y - Character::getRadius() - 30.f;   // above his head

    drawHealthBar(window, position.x - WIDTH / 2.f, y, WIDTH, HEIGHT, body.getHealth() / Character::MAX_HEALTH);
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
    drawHealthBar(window, c.x - BAR_WIDTH / 2.f, barY, BAR_WIDTH, BAR_HEIGHT, prisoner.getHealth() / Character::MAX_HEALTH);

    const std::string health = std::to_string(static_cast<int>(std::ceil(prisoner.getHealth()))) + " / " +
                               std::to_string(static_cast<int>(Character::MAX_HEALTH));
    drawText(window, font, health, 22, c.x, barY + BAR_HEIGHT / 2.f, PARCHMENT, 2.f);

    const Weapons::Weapon* weapon = prisoner.getWeaponType();
    drawText(window, font, weapon != nullptr ? weapon->name : "Mains nues", 34, c.x, bottom - 100.f, PARCHMENT, 4.f);

    if (weapon != nullptr && weapon->magazine > 0) {
        const std::string ammo = prisoner.isReloading()
            ? "Rechargement..."
            : std::to_string(prisoner.getAmmo()) + " / " + std::to_string(weapon->magazine);
        drawText(window, font, ammo, 30, c.x, bottom - 60.f, prisoner.isReloading() ? WALL_LIGHT : PARCHMENT, 3.f);
    }

    // Position reveal
    for (const Opponent& opponent : opponents) {
        if (opponent.bot.isRevealed()) drawOffscreenArrow(opponent.bot);
    }
    if (prisoner.isRevealed()) {
        drawText(window, font, "Ta position est révélée !", 40, c.x, c.y - 430.f, HEALTH_LOW, 4.f);
    }
    const std::string nextReveal = "Localisation dans " + std::to_string(static_cast<int>(std::ceil(periodicRevealTimer))) + " s";
    drawText(window, font, nextReveal, 24, c.x, c.y - 490.f, PARCHMENT, 2.f);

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
    drawText(window, font, "Tu t'es évadé : tu es le dernier prisonnier en vie", 36, c.x, c.y + 10.f, PARCHMENT, 3.f);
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

bool unstick(Character& p, const Map& map) {
    if (Character::canStandAt(p.getPosition(), map)) return true;
    for (float d = 2.f; d <= 40.f; d += 2.f) {
        for (const sf::Vector2f offset : {sf::Vector2f(d, 0.f), sf::Vector2f(-d, 0.f),
                                          sf::Vector2f(0.f, d), sf::Vector2f(0.f, -d)}) {
            if (Character::canStandAt(p.getPosition() + offset, map)) {
                p.pushBy(offset, map);
                return true;
            }
                                          }
    }
    return false;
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

    if (door ==nullptr) return;

    const GameMap::Texture previous = door->texture;
    door->texture = sameTexture(*door, Tiles::WALL_DOORWAY_OPEN) ? Tiles::WALL_DOORWAY_CLOSE.texture
                                                                 : Tiles::WALL_DOORWAY_OPEN.texture;
    MapGenerator::buildCellCollision(map, doorX, doorY);

    bool allowed = std::all_of(opponents.begin(), opponents.end(), [this](const Opponent& guard) {
        return Character::canStandAt(guard.bot.getPosition(), map);
    });
    allowed = allowed && std::all_of(wardens.begin(), wardens.end(), [this](const WardenUnit& unit) {
        return Player::canStandAt(unit.warden.getPosition(), map);
    });
    allowed = allowed && unstick(prisoner, map);

    if (!allowed) {   // quelqu'un gêne : on annule
        door->texture = previous;
        MapGenerator::buildCellCollision(map, doorX, doorY);
    }
}

// Opens the closest closed chest within reach of `who` (the player with E, or an opponent) and gives him its weapon
bool Game::openChestNear(Character& who) {
    const sf::Vector2f pos = who.getPosition();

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
    nearest->open();
    who.setWeapon(nearest->weapon);

    // Collision du coffre ouvert
    MapGenerator::buildCellCollision(map, nearest->x, nearest->y);

    return true;
}
