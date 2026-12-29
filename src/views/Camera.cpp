#include "views/Camera.h"

#include "core/Config.h"
#include <algorithm>
#include <cmath>

Camera::Camera()
    : m_center(0.f, 0.f),
      m_pixelSize(1.f) {}

void Camera::resize(const sf::Vector2u windowSize) {
    const float width = static_cast<float>(windowSize.x);
    const float height = std::max(1.f, static_cast<float>(windowSize.y));

    m_view.setSize(CAMERA_VISIBLE_HEIGHT * width / height, CAMERA_VISIBLE_HEIGHT);
    m_pixelSize = m_view.getSize().y / height;
}

void Camera::snapTo(const sf::Vector2f target, const sf::Vector2f shake) {
    m_center = target;
    applyCenter(shake);
}

void Camera::follow(const sf::Vector2f target, const sf::Vector2f shake, const sf::Time dt) {
    const float progress = 1.f - std::exp(-CAMERA_SMOOTHNESS * dt.asSeconds());
    m_center += (target - m_center) * progress;
    applyCenter(shake);
}

// Rounded to a full screen pixel, otherwise lines appear between the tiles
void Camera::applyCenter(const sf::Vector2f shake) {
    m_view.setCenter(std::round((m_center.x + shake.x) / m_pixelSize) * m_pixelSize,
                   std::round((m_center.y + shake.y) / m_pixelSize) * m_pixelSize);
}
