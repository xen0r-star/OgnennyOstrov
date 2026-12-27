#include "views/HudView.h"

#include "core/Config.h"
#include "models/weapons/Weapons.h"
#include "views/menu/Drawing.h"

#include <cmath>
#include <string>

namespace {
    // Text whose right edge is at `right`, vertically centered on y
    void drawTextRight(sf::RenderWindow& window, const sf::Font& font, const std::string& message,
                       const unsigned int size, const float right, const float y) {
        sf::Text text(sf::String::fromUtf8(message.begin(), message.end()), font, size);
        text.setFillColor(PARCHMENT);
        text.setOutlineColor(INK);
        text.setOutlineThickness(3.f);

        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width, bounds.top + bounds.height / 2.f);
        text.setPosition(right, y);
        window.draw(text);
    }
}

void HudView::draw(sf::RenderWindow& window, const sf::Font& font, const HudData& data) const {
    const sf::Vector2f c = windowCenter(window);

    drawPlayerStatus(window, font, data.player);

    // Top right: prisoners still alive and kills
    const float right = c.x + window.getView().getSize().x / 2.f;
    const float top = c.y - 600.f;
    drawTextRight(window, font, "En vie : " + std::to_string(data.alive), 24, right - 30.f, top + 35.f);
    drawTextRight(window, font, "Éliminations : " + std::to_string(data.kills), 24, right - 30.f, top + 68.f);

    // Position reveal
    for (const Character* enemy : data.revealedEnemies) {
        drawOffscreenArrow(window, data.player.getPosition(), enemy->getPosition());
    }
    if (data.player.isRevealed()) {
        drawText(window, font, "Ta position est révélée !", 40, c.x, c.y - 430.f, HEALTH_LOW, 4.f);
    }
    const std::string nextReveal = "Localisation dans " + std::to_string(static_cast<int>(std::ceil(data.revealTimer))) + " s";
    drawText(window, font, nextReveal, 32, c.x, c.y - 490.f, PARCHMENT, 2.f);
}

// Bottom of the screen: what he holds, with the health bar below it
void HudView::drawPlayerStatus(sf::RenderWindow& window, const sf::Font& font, const Character& player) const {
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

    // Health bar, with "75 / 100" written on it
    constexpr float BAR_WIDTH = 400.f;
    constexpr float BAR_HEIGHT = 28.f;
    const float barY = bottom - 60.f;
    drawHealthBar(window, c.x - BAR_WIDTH / 2.f, barY, BAR_WIDTH, BAR_HEIGHT, player.getHealth() / Character::MAX_HEALTH);

    const std::string health = std::to_string(static_cast<int>(std::ceil(player.getHealth()))) + " / " +
                               std::to_string(static_cast<int>(Character::MAX_HEALTH));
    drawText(window, font, health, 22, c.x, barY + BAR_HEIGHT / 2.f, PARCHMENT, 2.f);
}

// Red arrow around the middle of the screen, pointing to an enemy outside of the screen
void HudView::drawOffscreenArrow(sf::RenderWindow& window, const sf::Vector2f from, const sf::Vector2f target) const {
    const sf::Vector2f toTarget = target - from;
    const float distance = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y);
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