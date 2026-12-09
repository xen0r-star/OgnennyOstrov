#include "views/Weapons.h"

namespace WeaponAtlas {
    Point Pose::apply(const Point p) const {
        return { p.x, -(gripTo + (-p.y - gripFrom) * scale) };
    }

    float raiseNeeded(const float reachForward, const float gripForward, const float wallDistance) {
        const float free = (wallDistance + WALL_TOLERANCE) / UNIT;   // longueur libre devant le joueur
        if (free >= reachForward) return 0.f;

        const float fullyRaised = RAISED_GRIP + RAISED_SCALE * (reachForward - gripForward);
        if (reachForward <= fullyRaised) return 0.f;

        const float raise = (reachForward - free) / (reachForward - fullyRaised);
        return raise > 1.f ? 1.f : raise;
    }

    float raiseNeeded(const Sprite& s, const float wallDistance) {
        return raiseNeeded(reach(s), -s.handRight.y, wallDistance);
    }

    bool isBlocked(const Sprite& s, const float wallDistance) {
        return raiseNeeded(s, wallDistance) >= BLOCK_RAISE;
    }

    Pose poseFor(const float gripForward, const float raise) {
        return { 1.f + (RAISED_SCALE - 1.f) * raise, gripForward, gripForward + (RAISED_GRIP - gripForward) * raise };
    }
}
