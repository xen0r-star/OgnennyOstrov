#include "core/Settings.h"

#include <SFML/Audio.hpp>
#include <algorithm>

void Settings::changeBrightness(const int delta) {
    brightness = std::clamp(brightness + delta, 20, 100);
}

void Settings::changeVolume(const int delta) {
    volume = std::clamp(volume + delta, 0, 100);
    sf::Listener::setGlobalVolume(static_cast<float>(volume));
}

void Settings::changeCharacter(const int step) {
    character = (character + CHARACTER_COUNT + step) % CHARACTER_COUNT;
}
