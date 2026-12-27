#ifndef OGNENNYOSTROV_HUDVIEW_H
#define OGNENNYOSTROV_HUDVIEW_H

#include "models/entities/Character.h"
#include <SFML/Graphics.hpp>
#include <vector>

struct HudData {
  const Character& player;
  std::vector<const Character*> revealedEnemies;
  int alive;
  int kills;
  float revealTimer;
};

class HudView {
public:
  void draw(sf::RenderWindow& window, const sf::Font& font, const HudData& data) const;

private:
  void drawPlayerStatus(sf::RenderWindow& window, const sf::Font& font, const Character& player) const;
  void drawOffscreenArrow(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f target) const;
};

#endif // OGNENNYOSTROV_HUDVIEW_H