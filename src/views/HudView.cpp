#include "views/HudView.h"

#include "core/Config.h"
#include "models/weapons/Weapons.h"
#include "utils/Geometry.h"
#include "views/menu/Drawing.h"
#include <cmath>
#include <string>

namespace {
    constexpr float BAR_WIDTH = 400.f;
    constexpr float BAR_HEIGHT = 28.f;
    constexpr float ARROW_DISTANCE = 330.f;

    // The right edge of the text is at x, drawText only knows how to center
    void drawTextRight(
        sf::RenderWindow& window,
        const sf::Font& font, const std::string& message,
        const unsigned int size, const float x, const float y
    ) {
        sf::Text text(sf::String::fromUtf8(message.begin(), message.end()), font, size);
        text.setFillColor(PARCHMENT);
        text.setOutlineColor(INK);
        text.setOutlineThickness(3.f);

        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width, bounds.top + bounds.height / 2.f);
        text.setPosition(x, y);
        window.draw(text);
    }
}

void HudView::draw(sf::RenderWindow& window, const sf::Font& font, const World& world) const {
    drawPlayerStatus(window, font, world.getPlayer());
    drawCounters(window, font, world);
    drawRevealInfo(window, font, world);
}

void HudView::drawCounters(sf::RenderWindow& window, const sf::Font& font, const World& world) {
    const sf::Vector2f c = windowCenter(window);
    const float right = c.x + window.getView().getSize().x / 2.f;
    const float top = c.y - 600.f;

    const int alive = static_cast<int>(world.getOpponents().size()) + 1;
    drawTextRight(window, font, "En vie : " + std::to_string(alive), 24, right - 30.f, top + 35.f);
    drawTextRight(window, font, "Éliminations : " + std::to_string(world.getKills()), 24, right - 30.f, top + 68.f);
}

void HudView::drawRevealInfo(sf::RenderWindow& window, const sf::Font& font, const World& world) {
    const sf::Vector2f c = windowCenter(window);
    const Character& player = world.getPlayer();

    for (const Opponent& opponent : world.getOpponents()) {
        if (opponent.bot.isRevealed()) drawOffscreenArrow(window, player.getPosition(), opponent.bot.getPosition());
    }

    if (player.isRevealed()) {
        drawText(window, font, "Ta position est révélée !", 40, c.x, c.y - 430.f, HEALTH_LOW, 4.f);
    }

    const int seconds = static_cast<int>(std::ceil(world.getTimeBeforeReveal()));
    const std::string nextReveal = "Localisation dans " + std::to_string(seconds) + " s";
    drawText(window, font, nextReveal, 32, c.x, c.y - 490.f, PARCHMENT, 2.f);
}

void HudView::drawPlayerStatus(sf::RenderWindow& window, const sf::Font& font, const Character& player) {
    const sf::Vector2f c = windowCenter(window);
    const float bottom = c.y + 600.f;

    const Weapons::Weapon* weapon = player.getWeaponType();
    const bool usesAmmo = weapon != nullptr && weapon->magazine > 0;
    drawText(window, font, weapon != nullptr ? weapon->name : "Mains nues", 34,
             c.x, bottom - (usesAmmo ? 130.f : 95.f), PARCHMENT, 4.f);

    if (usesAmmo) {
        const std::string ammo = player.isReloading()
            ? "Rechargement..."
            : std::to_string(player.getAmmo()) + " / " + std::to_string(weapon->magazine);
        drawText(window, font, ammo, 30, c.x, bottom - 90.f, player.isReloading() ? WALL_LIGHT : PARCHMENT, 3.f);
    }

    const float barY = bottom - 60.f;
    const float ratio = player.getHealth() / Character::MAX_HEALTH;
    drawHealthBar(window, c.x - BAR_WIDTH / 2.f, barY, BAR_WIDTH, BAR_HEIGHT, ratio);

    const std::string health = std::to_string(static_cast<int>(std::ceil(player.getHealth()))) + " / " +
                               std::to_string(static_cast<int>(Character::MAX_HEALTH));
    drawText(window, font, health, 22, c.x, barY + BAR_HEIGHT / 2.f, PARCHMENT, 2.f);
}

// Shows the direction of a revealed enemy who is too far to be on the screen
void HudView::drawOffscreenArrow(sf::RenderWindow& window, const sf::Vector2f from, const sf::Vector2f target) {
    const sf::Vector2f toTarget = target - from;
    const float distance = length(toTarget);
    if (distance < CAMERA_VISIBLE_HEIGHT / 2.f) return;

    const sf::Vector2f direction = toTarget / distance;

    sf::ConvexShape arrow(3);
    arrow.setPoint(0, {22.f, 0.f});
    arrow.setPoint(1, {-14.f, -16.f});
    arrow.setPoint(2, {-14.f, 16.f});
    arrow.setPosition(windowCenter(window) + direction * ARROW_DISTANCE);
    arrow.setRotation(std::atan2(direction.y, direction.x) * 180.f / PI);
    arrow.setFillColor(sf::Color(230, 40, 40));
    arrow.setOutlineColor(INK);
    arrow.setOutlineThickness(3.f);
    window.draw(arrow);
}
