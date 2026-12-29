#include "core/Settings.h"

#include <SFML/Audio.hpp>
#include <algorithm>

Settings::Settings()
    : m_brightness(100),
      m_volume(100),
      m_character(0) {}

void Settings::changeBrightness(const int delta) {
    m_brightness = std::clamp(m_brightness + delta, 20, 100);
}

void Settings::changeVolume(const int delta) {
    m_volume = std::clamp(m_volume + delta, 0, 100);
    sf::Listener::setGlobalVolume(static_cast<float>(m_volume));
}

void Settings::changeCharacter(const int step) {
    m_character = (m_character + CHARACTER_COUNT + step) % CHARACTER_COUNT;
}
