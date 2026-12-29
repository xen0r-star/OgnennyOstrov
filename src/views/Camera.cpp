#include "views/Camera.h"

#include "core/Config.h"
#include <algorithm>
#include <cmath>

void Camera::resize(const sf::Vector2u windowSize) {
    const float width = static_cast<float>(windowSize.x);
    const float height = std::max(1.f, static_cast<float>(windowSize.y));

    view.setSize(CAMERA_VISIBLE_HEIGHT * width / height, CAMERA_VISIBLE_HEIGHT);
    pixelSize = view.getSize().y / height;
}

void Camera::snapTo(const sf::Vector2f target, const sf::Vector2f shake) {
    center = target;
    applyCenter(shake);
}

void Camera::follow(const sf::Vector2f target, const sf::Vector2f shake, const sf::Time dt) {
    const float progress = 1.f - std::exp(-CAMERA_SMOOTHNESS * dt.asSeconds());
    center += (target - center) * progress;
    applyCenter(shake);
}

// Rounded to a full screen pixel, otherwise lines appear between the tiles
void Camera::applyCenter(const sf::Vector2f shake) {
    view.setCenter(std::round((center.x + shake.x) / pixelSize) * pixelSize,
                   std::round((center.y + shake.y) / pixelSize) * pixelSize);
}
