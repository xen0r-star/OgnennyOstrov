#include "views/FogView.h"

#include "utils/Geometry.h"
#include <algorithm>
#include <cmath>
#include <vector>

FogView::FogView()
    : m_builtForWidth(0.f),
      m_builtForHeight(0.f) {}

void FogView::draw(sf::RenderWindow& window, const sf::Vector2f& worldFocus) {
    const sf::View gameView = window.getView();
    const sf::Vector2f size(window.getSize());
    const sf::Vector2f focus(window.mapCoordsToPixel(worldFocus, gameView));

    if (size.y != m_builtForHeight || size.x != m_builtForWidth) {
        build(size);
    }

    window.setView(sf::View(sf::FloatRect(0.f, 0.f, size.x, size.y)));
    sf::RenderStates states;
    states.transform.translate(focus);
    window.draw(m_vertices, states);
    window.setView(gameView);
}

void FogView::build(const sf::Vector2f size) {
    m_builtForWidth = size.x;
    m_builtForHeight = size.y;

    std::vector<float> radius;
    std::vector<int> alpha;
    const auto addRing = [&](const float ringRadius, const int ringAlpha) {
        radius.push_back(ringRadius);
        alpha.push_back(ringAlpha);
    };

    addRing(0.f, 0);
    addRing(CLEAR_RADIUS * size.y, 0);

    for (int i = 1; i <= FADE_STEPS; ++i) {
        const float t = static_cast<float>(i) / FADE_STEPS;
        const float smooth = t * t * (3.f - 2.f * t);
        addRing((CLEAR_RADIUS + (FOG_RADIUS - CLEAR_RADIUS) * t) * size.y, static_cast<int>(MAX_ALPHA * smooth));
    }

    // Far enough to always cover the whole window
    addRing((size.x + size.y) * 2.f, MAX_ALPHA);

    m_vertices.setPrimitiveType(sf::Triangles);
    m_vertices.clear();

    for (std::size_t r = 0; r + 1 < radius.size(); ++r) {
        for (int s = 0; s < SEGMENTS; ++s) {
            const float a0 = PI * 2 * static_cast<float>(s) / SEGMENTS;
            const float a1 = PI * 2 * static_cast<float>(s + 1) / SEGMENTS;

            const sf::Vertex v00(point(radius[r], a0),     color(alpha[r]));
            const sf::Vertex v01(point(radius[r], a1),     color(alpha[r]));
            const sf::Vertex v10(point(radius[r + 1], a0), color(alpha[r + 1]));
            const sf::Vertex v11(point(radius[r + 1], a1), color(alpha[r + 1]));

            for (const sf::Vertex& vertex : {v00, v10, v11, v00, v11, v01}) m_vertices.append(vertex);
        }
    }
}

sf::Vector2f FogView::point(const float r, const float angle) {
    return {std::cos(angle) * r, std::sin(angle) * r};
}

sf::Color FogView::color(const int alpha) {
    return {
        static_cast<sf::Uint8>(FOG_RED),
        static_cast<sf::Uint8>(FOG_GREEN),
        static_cast<sf::Uint8>(FOG_BLUE),
        static_cast<sf::Uint8>(std::clamp(alpha, 0, 255))
    };
}
