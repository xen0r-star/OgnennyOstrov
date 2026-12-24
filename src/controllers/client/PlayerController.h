#ifndef PLAYERCONTROLLER_H
#define PLAYERCONTROLLER_H

#include "models/entities/Prisoner.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>


class PlayerController {
public:
  void update(Prisoner& prisoner, const sf::RenderWindow& window, const sf::View& camera);

  void disarm() { triggerArmed = false; }

private:
  bool triggerArmed = false;
  bool usingPad = false ;

  sf::Vector2i lastMouse ;


};

#endif //PLAYERCONTROLLER_H
