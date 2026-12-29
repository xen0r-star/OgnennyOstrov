#include "views/WorldView.h"

#include "utils/Geometry.h"
#include "views/menu/Drawing.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <cmath>

namespace {
    constexpr int CONE_RAYS = 24;
    constexpr float REVEAL_MARKER_MARGIN = 18.f;

    constexpr float HEALTH_BAR_WIDTH = 70.f;
    constexpr float HEALTH_BAR_HEIGHT = 9.f;
    constexpr float HEALTH_BAR_MARGIN = 30.f;
}

void WorldView::reset(const World& world, const int playerSkin) {
    m_playerView.reset(world.getPlayer().getPosition());

    m_opponentViews.clear();
    for (const Opponent& opponent : world.getOpponents()) {
        // Every opponent gets a skin that is not the one of the player
        const int skin = (playerSkin + 1 + opponent.id) % PrisonerView::SKIN_COUNT;

        OpponentView view{PrisonerView(), skin};
        view.body.reset(opponent.bot.getPosition());
        m_opponentViews.push_back(view);
    }

    m_guardianViews.clear();
    for (const Guardian& guardian : world.getGuardians()) {
        PrisonerView view("assets/textures/warden.png");
        view.reset(guardian.getPosition());
        m_guardianViews.push_back(view);
    }
}

void WorldView::updatePlayer(const sf::Time dt, const World& world) {
    const Player& player = world.getPlayer();
    m_playerView.update(dt, player, player.isHidden(world.getMap()));
    m_combatView.update(dt);
}

void WorldView::updateOpponents(const sf::Time dt, const World& world) {
    for (const Opponent& opponent : world.getOpponents()) {
        m_opponentViews[opponent.id].body.update(dt, opponent.bot, opponent.bot.isHidden(world.getMap()));
    }
}

void WorldView::updateGuardians(const sf::Time dt, const World& world) {
    const std::vector<Guardian>& guardians = world.getGuardians();
    for (std::size_t i = 0; i < guardians.size(); ++i) {
        m_guardianViews[i].update(dt, guardians[i], false);
    }
}

void WorldView::draw(sf::RenderWindow& window, const World& world, const sf::View& camera, const int playerSkin) {
    const Map& map = world.getMap();
    const Player& player = world.getPlayer();
    const Combat& playerCombat = world.getPlayerCombat();
    const std::vector<Opponent>& opponents = world.getOpponents();
    const std::vector<Guardian>& guardians = world.getGuardians();

    const sf::Texture& weapons = m_playerView.getWeaponTexture();
    const float texelScale = m_playerView.getWeaponTexelScale();

    window.setView(camera);

    m_mapView.drawGround(window, map);
    for (const Guardian& guardian : guardians) drawVisionCone(window, guardian, map);

    m_combatView.drawGround(window, playerCombat, weapons, texelScale);
    for (const Opponent& opponent : opponents) {
        m_combatView.drawGround(window, opponent.combat, weapons, texelScale);
    }

    for (std::size_t i = 0; i < guardians.size(); ++i) {
        m_guardianViews[i].draw(window, guardians[i], 0);
    }
    for (const Opponent& opponent : opponents) {
        const OpponentView& view = m_opponentViews[opponent.id];
        view.body.draw(window, opponent.bot, view.skin);
    }
    for (const Opponent& opponent : opponents) drawHealth(window, opponent.bot);
    m_playerView.draw(window, player, playerSkin);

    m_combatView.drawAir(window, playerCombat, weapons, texelScale);
    for (const Opponent& opponent : opponents) {
        m_combatView.drawAir(window, opponent.combat, weapons, texelScale);
    }

    m_mapView.drawOverlay(window, map);
    m_fogView.draw(window, player.getPosition());

    // After the fog because a revealed prisoner is visible from everywhere
    if (player.isRevealed()) drawRevealMarker(window, player);
    for (const Opponent& opponent : opponents) {
        if (opponent.bot.isRevealed()) drawRevealMarker(window, opponent.bot);
    }
}

// Fan of rays, each one stops at the first wall
void WorldView::drawVisionCone(sf::RenderWindow& window, const Guardian& guardian, const Map& map) {
    const sf::Color color(230, 70, 50, 55);

    const sf::Vector2f eye = guardian.getPosition();
    const sf::Vector2f facing = guardian.getFacing();
    const float facingAngle = std::atan2(facing.y, facing.x);

    sf::VertexArray cone(sf::TriangleFan);
    cone.append(sf::Vertex(eye, color));

    for (int i = 0; i <= CONE_RAYS; ++i) {
        const float progress = static_cast<float>(i) / CONE_RAYS - 0.5f;
        const float angle = facingAngle + progress * Guardian::VIEW_ANGLE * DEG_TO_RAD;
        const sf::Vector2f ray(std::cos(angle), std::sin(angle));
        const float reach = Character::castRay(eye, ray, Guardian::VIEW_RANGE, map);
        cone.append(sf::Vertex(eye + ray * reach, color));
    }

    window.draw(cone);
}

void WorldView::drawRevealMarker(sf::RenderWindow& window, const Character& target) {
    const float radius = Character::getRadius() + REVEAL_MARKER_MARGIN;

    sf::CircleShape ring(radius);
    ring.setOrigin(radius, radius);
    ring.setPosition(target.getPosition());
    ring.setFillColor(sf::Color(220, 40, 40, 60));
    ring.setOutlineColor(sf::Color(230, 40, 40));
    ring.setOutlineThickness(6.f);
    window.draw(ring);
}

void WorldView::drawHealth(sf::RenderWindow& window, const Character& character) {
    if (character.getHealth() >= Character::MAX_HEALTH) return;

    const sf::Vector2f position = character.getPosition();
    const float x = position.x - HEALTH_BAR_WIDTH / 2.f;
    const float y = position.y - Character::getRadius() - HEALTH_BAR_MARGIN;
    const float ratio = character.getHealth() / Character::MAX_HEALTH;

    drawHealthBar(window, x, y, HEALTH_BAR_WIDTH, HEALTH_BAR_HEIGHT, ratio);
}
