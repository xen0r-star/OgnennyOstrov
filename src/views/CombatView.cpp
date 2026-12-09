#include "views/CombatView.h"

#include "views/Weapons.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <algorithm>
#include <cmath>

namespace {
    constexpr float PI = 3.14159265f;
    constexpr float RAD_TO_DEG = 180.f / PI;

    using Kind = Combat::EffectKind;
    using Style = Weapons::AttackStyle;
}

CombatView::CombatView() : circle(1.f, 28) {}

void CombatView::update(const sf::Time dt) {
    time += dt.asSeconds();
}

void CombatView::drawGround(sf::RenderWindow& window, const Combat& combat, const sf::Texture& weaponTexture,
                            const float texelScale) const {
    for (const Combat::Effect& e : combat.effects()) {
        if (e.kind == Kind::Scorch) drawScorch(window, e);
    }
    for (const Combat::Effect& e : combat.effects()) {
        if (e.kind == Kind::Fire) drawFire(window, e);
    }
    for (const Combat::Placed& item : combat.placed()) {
        drawWeaponSprite(window, weaponTexture, texelScale, item.weaponIndex, item.position, item.rotation, 0.8f);
        drawPlacedLight(window, item);
    }
}

void CombatView::drawAir(sf::RenderWindow& window, const Combat& combat, const sf::Texture& weaponTexture,
                         const float texelScale) const {
    for (const Combat::Projectile& p : combat.projectiles()) drawProjectile(window, p, weaponTexture, texelScale);

    for (const Combat::Effect& e : combat.effects()) {
        switch (e.kind) {
            case Kind::SmokePuff: drawSmokePuff(window, e); break;
            case Kind::Explosion: drawExplosion(window, e); break;
            case Kind::Spark:     drawSpark(window, e); break;
            case Kind::Slash:     drawSlash(window, e); break;
            case Kind::Bolt:      drawBolt(window, e); break;
            default: break;
        }
    }

    // Smoke last: it hides what is inside, the player too
    for (const Combat::Effect& e : combat.effects()) {
        if (e.kind == Kind::Smoke) drawSmoke(window, e);
    }
}

// Same value for the same (seed, index): an effect keeps its look from one frame to the next
float CombatView::hash01(const unsigned seed, const unsigned index) {
    unsigned x = seed * 747796405u + index * 2891336453u + 12345u;
    x ^= x >> 16; x *= 2246822519u;
    x ^= x >> 13; x *= 3266489917u;
    x ^= x >> 16;
    return static_cast<float>(x & 0xFFFFFFu) / 16777216.f;
}

float CombatView::clamp01(const float v) {
    return std::clamp(v, 0.f, 1.f);
}

sf::Color CombatView::rgba(const float r, const float g, const float b, const float a) {
    return sf::Color(static_cast<sf::Uint8>(std::clamp(r, 0.f, 255.f)), static_cast<sf::Uint8>(std::clamp(g, 0.f, 255.f)),
                     static_cast<sf::Uint8>(std::clamp(b, 0.f, 255.f)), static_cast<sf::Uint8>(std::clamp(a, 0.f, 255.f)));
}

void CombatView::disc(sf::RenderWindow& window, const sf::Vector2f position, const float radius, const sf::Color color) const {
    if (radius <= 0.f || color.a == 0) return;
    circle.setRadius(radius);
    circle.setOrigin(radius, radius);
    circle.setPosition(position);
    circle.setFillColor(color);
    circle.setOutlineThickness(0.f);
    window.draw(circle);
}

void CombatView::ring(sf::RenderWindow& window, const sf::Vector2f position, const float radius, const float thickness,
                      const sf::Color color) const {
    if (radius <= 0.f || color.a == 0) return;
    circle.setRadius(radius);
    circle.setOrigin(radius, radius);
    circle.setPosition(position);
    circle.setFillColor(sf::Color::Transparent);
    circle.setOutlineColor(color);
    circle.setOutlineThickness(thickness);
    window.draw(circle);
    circle.setOutlineThickness(0.f);
}

void CombatView::rect(sf::RenderWindow& window, const sf::Vector2f center, const sf::Vector2f size, const float rotation,
                      const sf::Color color) const {
    if (color.a == 0) return;
    box.setSize(size);
    box.setOrigin(size.x / 2.f, size.y / 2.f);
    box.setPosition(center);
    box.setRotation(rotation);
    box.setFillColor(color);
    window.draw(box);
}

void CombatView::line(sf::RenderWindow& window, const sf::Vector2f from, const sf::Vector2f to, const float width,
                      const sf::Color color) const {
    const sf::Vector2f d = to - from;
    const float length = std::sqrt(d.x * d.x + d.y * d.y);
    if (length < 0.01f) return;
    rect(window, (from + to) / 2.f, {length, width}, std::atan2(d.y, d.x) * RAD_TO_DEG, color);
}

void CombatView::drawWeaponSprite(sf::RenderWindow& window, const sf::Texture& texture, const float texelScale,
                                  const int weaponIndex, const sf::Vector2f position, const float rotation,
                                  const float scale) const {
    const WeaponAtlas::Sprite* weapon = WeaponAtlas::find(weaponIndex);
    if (weapon == nullptr || texelScale <= 0.f) return;

    const int cell = static_cast<int>(std::lround(WeaponAtlas::CELL * texelScale));
    sf::Sprite sprite(texture, sf::IntRect(weapon->col * cell, weapon->row * cell, cell, cell));
    sprite.setOrigin(cell / 2.f, cell / 2.f);
    const float k = WeaponAtlas::UNIT / texelScale * scale;
    sprite.setScale(k, k);
    sprite.setRotation(rotation);
    sprite.setPosition(position);
    window.draw(sprite);
}

void CombatView::drawScorch(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float f = e.age / e.duration;
    const float alpha = 130.f * (1.f - f);
    disc(window, e.position, e.radius, rgba(30, 22, 16, alpha));
    disc(window, e.position, e.radius * 0.6f, rgba(12, 9, 7, alpha));
}

void CombatView::drawFire(sf::RenderWindow& window, const Combat::Effect& e) const {
    // Lights up quickly, burns out during the last second
    const float fade = clamp01(e.age / 0.4f) * clamp01((e.duration - e.age) / 1.2f);
    disc(window, e.position, e.radius * 0.95f, rgba(35, 15, 5, 110.f * fade));

    for (unsigned i = 0; i < 12; ++i) {
        const float angle = hash01(e.seed, i * 3) * 2.f * PI;
        const float distance = std::sqrt(hash01(e.seed, i * 3 + 1)) * e.radius * 0.8f;
        const float phase = hash01(e.seed, i * 3 + 2) * 6.28f;
        const float flicker = 0.6f + 0.4f * std::sin(time * 10.f + phase * 5.f);
        const sf::Vector2f at = e.position + sf::Vector2f(std::cos(angle), std::sin(angle)) * distance;

        disc(window, at, e.radius * 0.30f * flicker, rgba(230, 70 + 80 * flicker, 20, 190.f * fade));
        disc(window, at, e.radius * 0.15f * flicker, rgba(255, 220, 90, 200.f * fade));
    }
}

void CombatView::drawPlacedLight(sf::RenderWindow& window, const Combat::Placed& item) const {
    bool on;
    if (item.style == Style::C4) {
        on = std::fmod(item.age, 1.f) < 0.15f;
    } else {
        on = item.age >= item.armTime && std::fmod(item.age, 0.5f) < 0.12f;   // armed: blinks faster
    }
    disc(window, item.position, 3.f, on ? rgba(255, 50, 40, 255) : rgba(90, 20, 20, 200));
    if (on) disc(window, item.position, 8.f, rgba(255, 60, 40, 70));
}

void CombatView::drawProjectile(sf::RenderWindow& window, const Combat::Projectile& p, const sf::Texture& texture,
                                const float texelScale) const {
    const float speed = std::sqrt(p.velocity.x * p.velocity.x + p.velocity.y * p.velocity.y);
    const sf::Vector2f dir = speed > 0.001f ? p.velocity / speed : sf::Vector2f(1.f, 0.f);
    const float angle = std::atan2(dir.y, dir.x) * RAD_TO_DEG;

    switch (p.style) {
        case Style::Bullet: {   // tracer, longer for the faster bullets
            const float length = std::clamp(speed * 0.025f, 18.f, 80.f);
            const sf::Vector2f middle = p.position - dir * (length / 2.f);
            rect(window, middle, {length, 2.8f}, angle, rgba(255, 220, 120, 200));
            rect(window, middle + dir * (length * 0.2f), {length * 0.6f, 1.3f}, angle, rgba(255, 255, 230, 255));
            break;
        }
        case Style::Pellets:
            rect(window, p.position - dir * 5.f, {10.f, 2.2f}, angle, rgba(255, 205, 110, 230));
            break;
        case Style::Flame: {   // grows and goes from yellow to dark red while it dies
            const float f = clamp01(p.age / p.life);
            const float radius = 5.f + 20.f * f;
            const float alpha = 230.f * std::pow(1.f - f, 0.8f);
            disc(window, p.position, radius, rgba(255 - 150 * f, 150 - 110 * f, 30 - 20 * f, alpha * 0.8f));
            disc(window, p.position, radius * 0.55f, rgba(255, 235 - 120 * f, 110 - 90 * f, alpha));
            break;
        }
        case Style::Rocket: {
            const float flicker = 0.8f + 0.4f * std::sin(time * 60.f + p.age * 40.f);
            disc(window, p.position - dir * 15.f, 5.f * flicker, rgba(255, 150, 40, 230));
            disc(window, p.position - dir * 13.f, 2.8f * flicker, rgba(255, 240, 170, 255));
            rect(window, p.position - dir * 4.f, {17.f, 6.f}, angle, rgba(100, 106, 116, 255));
            rect(window, p.position - dir * 9.f, {5.f, 11.f}, angle, rgba(70, 75, 85, 255));   // fins
            disc(window, p.position + dir * 5.f, 3.6f, rgba(205, 60, 45, 255));                 // warhead
            break;
        }
        case Style::Grenade:
            disc(window, p.position, 6.5f, rgba(35, 45, 28, 255));
            disc(window, p.position, 5.f, rgba(78, 98, 56, 255));
            disc(window, p.position - dir * 2.f, 1.8f, rgba(170, 190, 130, 255));
            break;
        case Style::Molotov:
        case Style::Dynamite:
        case Style::Smoke: {
            drawWeaponSprite(window, texture, texelScale, p.weaponIndex, p.position, p.spin * RAD_TO_DEG, 0.8f);

            if (p.style == Style::Dynamite) {   // lit fuse
                const WeaponAtlas::Sprite* weapon = WeaponAtlas::find(p.weaponIndex);
                const float half = weapon != nullptr ? weapon->length * 0.5f * WeaponAtlas::UNIT * 0.8f : 16.f;
                const sf::Vector2f top = p.position + sf::Vector2f(std::sin(p.spin), -std::cos(p.spin)) * half;
                const float flicker = 0.7f + 0.5f * std::sin(time * 50.f);
                disc(window, top, 4.f * flicker, rgba(255, 170, 40, 230));
                disc(window, top, 2.f * flicker, rgba(255, 245, 190, 255));
            }
            break;
        }
        default:
            break;
    }
}

void CombatView::drawExplosion(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float f = clamp01(e.age / e.duration);
    const float grow = 1.f - std::pow(1.f - f, 3.f);   // fast at the start, then slows down
    const float alpha = 255.f * std::pow(1.f - f, 1.2f);

    disc(window, e.position, e.radius * grow * 0.95f, rgba(255, 110, 20, alpha * 0.65f));
    disc(window, e.position, e.radius * grow * 0.70f, rgba(255, 185, 60, alpha * 0.85f));
    disc(window, e.position, e.radius * 0.40f * (1.f - f), rgba(255, 250, 205, alpha));
    ring(window, e.position, e.radius * grow * 1.05f, 3.f, rgba(255, 255, 255, alpha * 0.55f));   // shockwave

    for (unsigned i = 0; i < 10; ++i) {   // embers
        const float angle = hash01(e.seed, i) * 2.f * PI;
        const float distance = e.radius * grow * (0.7f + 0.6f * hash01(e.seed, i + 50));
        disc(window, e.position + sf::Vector2f(std::cos(angle), std::sin(angle)) * distance,
             3.f * (1.f - f), rgba(255, 200, 90, alpha));
    }
}

void CombatView::drawSmokePuff(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float f = clamp01(e.age / e.duration);
    disc(window, e.position, e.radius * (0.4f + 0.6f * f), rgba(200, 200, 200, 150.f * (1.f - f)));
}

void CombatView::drawSmoke(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float fade = clamp01(e.age / 0.5f) * clamp01((e.duration - e.age) / 1.5f);
    const float growth = std::min(1.f, 0.25f + e.age / 1.2f);

    for (unsigned i = 0; i < 14; ++i) {
        const float angle = hash01(e.seed, i * 3) * 2.f * PI + time * 0.15f * (i % 2 == 0 ? 1.f : -1.f);
        const float distance = std::sqrt(hash01(e.seed, i * 3 + 1)) * e.radius * 0.65f * growth;
        const float size = e.radius * (0.32f + 0.25f * hash01(e.seed, i * 3 + 2)) * growth;
        const float tone = 150.f + 50.f * hash01(e.seed, i + 99);
        disc(window, e.position + sf::Vector2f(std::cos(angle), std::sin(angle)) * distance, size,
             rgba(tone, tone, tone, 150.f * fade));
    }
}

void CombatView::drawSpark(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float f = clamp01(e.age / e.duration);
    for (unsigned i = 0; i < 5; ++i) {
        const float angle = (e.angle + (hash01(e.seed, i) - 0.5f) * 120.f) / RAD_TO_DEG;
        const sf::Vector2f dir(std::cos(angle), std::sin(angle));
        const float length = e.radius * (0.4f + 0.6f * f) * (0.6f + 0.4f * hash01(e.seed, i + 10));
        line(window, e.position + dir * (length * 0.35f), e.position + dir * length, 2.f, rgba(255, 225, 130, 255.f * (1.f - f)));
    }
}

// Melee trail: an arc that follows the swing, or a glint for a thrust
void CombatView::drawSlash(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float f = clamp01(e.age / e.duration);
    const float fade = std::pow(1.f - f, 0.6f);

    if (e.arc < 1.f) {   // thrust
        const float rad = e.angle / RAD_TO_DEG;
        const sf::Vector2f dir(std::cos(rad), std::sin(rad));
        const float tip = e.radius * (0.7f + 0.3f * std::sin(PI * clamp01(f * 1.5f)));
        line(window, e.position + dir * (e.radius * 0.5f), e.position + dir * tip, 4.f, rgba(255, 255, 255, 190.f * fade));
        return;
    }

    // Goes from the right (+arc/2) to the left (-arc/2) of the aim, like the weapon
    const float progress = clamp01(f / 0.75f);
    const float start = e.angle + e.arc * 0.5f;
    const float head = start - e.arc * progress;
    constexpr int STEPS = 14;

    sf::VertexArray strip(sf::TriangleStrip);
    for (int i = 0; i <= STEPS; ++i) {
        const float t = static_cast<float>(i) / STEPS;   // 0 = tail, 1 = head
        const float rad = (start + (head - start) * t) / RAD_TO_DEG;
        const sf::Vector2f dir(std::cos(rad), std::sin(rad));
        strip.append(sf::Vertex(e.position + dir * (e.radius * 0.45f), rgba(255, 255, 255, 0.f)));
        strip.append(sf::Vertex(e.position + dir * e.radius, rgba(255, 255, 255, 210.f * t * t * fade)));
    }
    window.draw(strip);
}

// Taser: zigzag that changes 30 times a second
void CombatView::drawBolt(sf::RenderWindow& window, const Combat::Effect& e) const {
    const float fade = 1.f - clamp01(e.age / e.duration);
    const sf::Vector2f d = e.target - e.position;
    const float length = std::sqrt(d.x * d.x + d.y * d.y);
    if (length < 1.f) return;

    const sf::Vector2f dir = d / length;
    const sf::Vector2f normal(-dir.y, dir.x);
    const unsigned frame = static_cast<unsigned>(time * 30.f) + e.seed;
    constexpr int SEGMENTS = 10;

    sf::Vector2f previous = e.position;
    for (int i = 1; i <= SEGMENTS; ++i) {
        const float t = static_cast<float>(i) / SEGMENTS;
        const float offset = i == SEGMENTS ? 0.f : (hash01(frame, static_cast<unsigned>(i)) - 0.5f) * 16.f;
        const sf::Vector2f next = e.position + dir * (length * t) + normal * offset;
        line(window, previous, next, 4.f, rgba(90, 170, 255, 120.f * fade));
        line(window, previous, next, 1.6f, rgba(235, 248, 255, 255.f * fade));
        previous = next;
    }
}
