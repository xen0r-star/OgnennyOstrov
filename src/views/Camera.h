#ifndef OGNENNYOSTROV_CAMERA_H
#define OGNENNYOSTROV_CAMERA_H

#include <SFML/Graphics/View.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

/** View of the world that follows the player */

class Camera {
public:
    void resize(sf::Vector2u windowSize);
    void snapTo(sf::Vector2f target, sf::Vector2f shake);
    void follow(sf::Vector2f target, sf::Vector2f shake, sf::Time dt);

    [[nodiscard]] const sf::View& getView() const { return view; }

private:
    void applyCenter(sf::Vector2f shake);

    sf::View view;
    sf::Vector2f center{0.f, 0.f};
    float pixelSize = 1.f;   // size of one screen pixel in the world
};

#endif // OGNENNYOSTROV_CAMERA_H
