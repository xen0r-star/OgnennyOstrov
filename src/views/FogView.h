#ifndef OGNENNYOSTROV_FOGVIEW_H
#define OGNENNYOSTROV_FOGVIEW_H

#include <SFML/Graphics.hpp>

/** Dark fog that leaves a clear circle around the player */

class FogView {
public:
    // Part of the window height
    static constexpr float CLEAR_RADIUS = 0.30f;
    static constexpr float FOG_RADIUS = 0.85f;

    static constexpr int MAX_ALPHA = 225;
    static constexpr int FOG_RED = 8;
    static constexpr int FOG_GREEN = 10;
    static constexpr int FOG_BLUE = 18;

    FogView();

    void draw(sf::RenderWindow& window, const sf::Vector2f& worldFocus);

private:
    static constexpr int SEGMENTS = 48;
    static constexpr int FADE_STEPS = 10;

    void build(sf::Vector2f size);
    static sf::Vector2f point(float r, float angle);
    static sf::Color color(int alpha);

    sf::VertexArray m_vertices;
    // The fog is only built again when the window size changes
    float m_builtForWidth;
    float m_builtForHeight;
};

#endif // OGNENNYOSTROV_FOGVIEW_H
