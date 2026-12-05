#ifndef PLAYERCONTROLLER_H
#define PLAYERCONTROLLER_H

#include "models/entities/Prisoner.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>


class PlayerController {
public:
  void update(Prisoner& prisoner, const sf::RenderWindow& window, const sf::View& camera);

  void disarm() { triggerArmed = false; }   // the click on Play / Resume must not be a shot

private:
  bool triggerArmed = false;
};

#endif //PLAYERCONTROLLER_H
