#include "models/entities/Bot.h"

#include "core/Config.h"
#include "models/map/PathFinding.h"
#include "models/weapons/Weapons.h"
#include <cmath>

namespace {
    // Réglages : touche uniquement à ces chiffres pour changer la difficulté
    constexpr float WALK = 0.45f;            // vitesse en patrouille (x vitesse du joueur)
    constexpr float RUN = 0.8f;              // vitesse en poursuite
    constexpr float VIEW_RANGE = 650.f;      // distance de vue (px)
    constexpr float VIEW_COS = 0.5f;         // cône de vision : 0.5 = 120° au total
    constexpr float FEEL_RANGE = 140.f;      // tout près, il te sent même dans son dos
    constexpr float REACTION_TIME = 0.5f;    // temps avant de te poursuivre
    constexpr float FORGET_TIME = 1.5f;      // méfiant sans te voir -> il oublie
    constexpr float AIM_TIME = 0.4f;         // il vise avant son premier tir (le temps de bouger)
    constexpr float SHOT_INTERVAL = 0.9f;    // temps entre deux tirs
    constexpr float SEARCH_TIME = 5.f;       // durée de la recherche
    constexpr float HUNT_TIME = 45.f;        // s'il n'est pas arrivé au bout de 45 s (bloqué), il abandonne
    constexpr float HUNT = 0.9f;             // vitesse quand il court vers une position révélée (toujours moins vite que toi)
    constexpr float WEAK_HEALTH = 30.f;      // sous 30 PV, il fuit au lieu de se battre
    constexpr float FLEE_TIME = 4.f;         // il fuit pendant 4 s
    constexpr float AVOID_TIME = 1.5f;       // il s'écarte d'un gardien pendant 1,5 s
    constexpr float STRAFE = 0.3f;           // vitesse quand il se décale en tirant
    constexpr float STRAFE_TIME = 1.5f;      // il change de côté toutes les 1,5 s

    float length(const sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

    float dot(const sf::Vector2f a, const sf::Vector2f b) { return a.x * b.x + a.y * b.y; }

    // Numéro d'une arme dans Weapons::ALL (c'est ce que setWeapon attend)
    int weaponIndex(const Weapons::Weapon& weapon) {
        for (std::size_t i = 0; i < Weapons::ALL.size(); ++i) {
            if (Weapons::ALL[i] == &weapon) return static_cast<int>(i);
        }
        return -1;
    }
}

Bot::Bot(const unsigned int seed, const BotType type) : Character({0.f, 0.f}), rng(seed), type(type) {
    setWeapon(weaponIndex(Weapons::PISTOL));
}

// ---------- Le chef d'orchestre : percevoir, décider, agir ----------
void Bot::update(const sf::Time dt, const Map& map) {
    if (this->target == nullptr) return;
    const Character& target = *this->target;
    const bool smoke = targetInSmoke;
    if (type == BotType::Chaser && state == BotState::Patrol) hunt(target.getPosition(), map);

    const float seconds = dt.asSeconds();
    timeInState += seconds;
    exploreDelay -= seconds;
    trigger = false;

    // 1. PERCEVOIR
    const bool seen = sees(target, map, smoke);
    if (seen) lastSeen = target.getPosition();
    const float distance = length(target.getPosition() - getPosition());

    // 2 + 3. DÉCIDER ET AGIR
    // Peu de PV et un ennemi en vue : il fuit au lieu de se battre
    if (seen && isWeak() && state != BotState::Flee) {
        danger = lastSeen;
        changeState(BotState::Flee);
    }

    switch (state) {
        case BotState::Patrol:
            if (seen) changeState(BotState::Suspicious);
            else patrol(seconds, map);
            break;
        case BotState::Suspicious: suspicious(seen);                  break;
        case BotState::Chase:      chase(seen, distance);             break;
        case BotState::Shoot:      shoot(seconds, seen, distance);    break;
        case BotState::Search:     search(seen);                      break;
        case BotState::Hunt:       followPath(seen, HUNT);                       break;
        case BotState::Explore:    followPath(seen, WALK);                       break;
        case BotState::Avoid:      moveAway(RUN, BotState::Patrol, AVOID_TIME);  break;
        case BotState::Flee:       moveAway(RUN, BotState::Patrol, FLEE_TIME);   break;
    }

    // Le corps fait le reste, comme pour le joueur : murs, cadence de tir, munitions, rechargement
    setAimDirection(facing);
    setTrigger(trigger);
    Character::update(dt, map);
}

void Bot::alert(const sf::Vector2f position) {
    lastSeen = position;
    danger = position;
    if (state == BotState::Flee) return;   // il fuit déjà
    if (state == BotState::Patrol || state == BotState::Suspicious || state == BotState::Explore) changeState(BotState::Search);
}

// On ne court pas après une position révélée si on est déjà en plein combat
void Bot::hunt(const sf::Vector2f position, const Map& map) {
    if (state == BotState::Chase || state == BotState::Shoot || state == BotState::Flee) return;
    if (isWeak()) return;   // trop faible pour aller chercher la bagarre

    path = findPath(map, getPosition(), position);
    nextPoint = 0;
    lastSeen = position;
    changeState(path.empty() ? BotState::Search : BotState::Hunt);
}

void Bot::explore(const sf::Vector2f chest, const Map& map) {
    path = findPath(map, getPosition(), chest);
    nextPoint = 0;
    if (path.empty()) exploreDelay = 5.f;   // caisse inaccessible : il se balade et réessaiera dans 5 s
    else changeState(BotState::Explore);
}

// Seulement quand il se balade : en combat, il ne regarde pas les gardiens
void Bot::avoid(const sf::Vector2f warden) {
    if (state != BotState::Patrol && state != BotState::Explore) return;
    danger = warden;
    changeState(BotState::Avoid);
}

// ---------- Les états ----------
void Bot::patrol(const float dt, const Map& map) {
    if (pause > 0.f) { pause -= dt; stop(); return; }

    if (!hasPatrolPoint) {
        hasPatrolPoint = pickPatrolPoint(map);
        patrolTime = 0.f;
        if (!hasPatrolPoint) { pause = 0.5f; return; }   // rien trouvé, on réessaie plus tard
    }

    patrolTime += dt;
    const bool arrived = length(patrolPoint - getPosition()) < 10.f;

    if (arrived || patrolTime > 6.f) {   // 6 s sans arriver = il est bloqué, il change d'idée
        hasPatrolPoint = false;
        pause = randomBetween(0.5f, 2.f); // pause au hasard = "il réfléchit"
        stop();
        return;
    }
    moveTowards(patrolPoint, WALK);
}

void Bot::suspicious(const bool sees) {
    stop();
    lookAt(lastSeen);   // il se tourne vers toi

    if (sees && timeInState > REACTION_TIME)       changeState(BotState::Chase);   // "c'est bien lui !"
    else if (!sees && timeInState > FORGET_TIME)   changeState(BotState::Patrol);  // "j'ai rêvé"
}

void Bot::chase(const bool sees, const float distance) {
    moveTowards(lastSeen, RUN);

    if (sees && distance < shootRange())   changeState(BotState::Shoot);
    else if (!sees)                       changeState(BotState::Search);
}

void Bot::shoot(const float dt, const bool sees, const float distance) {
    lookAt(lastSeen);   // il te vise

    // Il se décale sur le côté en tirant (et change de côté toutes les 1,5 s) :
    // plus dur à toucher, et s'il y a un coin de mur devant son arme, il finit par en sortir
    const bool left = static_cast<int>(timeInState / STRAFE_TIME) % 2 == 0;
    const sf::Vector2f side(-facing.y, facing.x);
    setDirection(side * (left ? STRAFE : -STRAFE));

    // Tu t'es caché ou éloigné : il te court après
    if (!sees || distance > shootRange() * 1.2f) { changeState(BotState::Chase); return; }

    shotTimer -= dt;
    if (timeInState > AIM_TIME && shotTimer <= 0.f) {
        trigger = true;              // il appuie sur la gâchette pendant UNE frame = un tir
        shotTimer = SHOT_INTERVAL;
    }
}

void Bot::search(const bool sees) {
    if (sees) { changeState(BotState::Chase); return; }

    moveTowards(lastSeen, WALK);   // il va voir là où tu étais (il s'arrête tout seul en arrivant)

    if (timeInState > SEARCH_TIME) changeState(BotState::Patrol);
}

// Hunt et Explore : il suit le chemin point par point, en contournant les murs
void Bot::followPath(const bool sees, const float speed) {
    if (sees) { changeState(BotState::Suspicious); return; }   // un ennemi en chemin : il s'en occupe d'abord

    const bool arrived = nextPoint >= path.size();
    if (arrived || timeInState > HUNT_TIME) {
        // Chasse : arrivé, il cherche autour. Exploration : arrivé (ou bloqué), il reprend sa balade.
        changeState(state == BotState::Hunt ? BotState::Search : BotState::Patrol);
        return;
    }

    moveTowards(path[nextPoint], speed);
    if (length(path[nextPoint] - getPosition()) < 24.f) ++nextPoint;   // point atteint : le suivant
}

// Avoid et Flee : il court à l'opposé du danger pendant un moment, sans tirer
void Bot::moveAway(const float speed, const BotState after, const float duration) {
    const sf::Vector2f away = getPosition() - danger;
    const float l = length(away);
    const sf::Vector2f direction = l > 0.001f ? away / l : facing;

    moveTowards(getPosition() + direction * 100.f, speed);
    if (timeInState > duration) changeState(after);
}

// ---------- Les outils ----------
void Bot::moveTowards(const sf::Vector2f point, const float speedFactor) {
    if (length(point - getPosition()) < 10.f) { stop(); return; }

    lookAt(point);
    setDirection(facing * speedFactor);   // direction plus courte = il va moins vite
}

void Bot::lookAt(const sf::Vector2f point) {
    const sf::Vector2f toPoint = point - getPosition();
    const float l = length(toPoint);
    if (l > 0.001f) facing = toPoint / l;   // s'il est pile dessus, il garde sa direction
}

void Bot::stop() {
    setDirection({0.f, 0.f});
}

// Trop faible pour se battre : peu de PV, ou pas d'arme
bool Bot::isWeak() const {
    return getHealth() < WEAK_HEALTH || getWeaponType() == nullptr;
}

// Distance (de centre à centre) à laquelle il commence à attaquer
float Bot::shootRange() const {
    const Weapons::Weapon* weapon = getWeaponType();
    if (weapon == nullptr) return 0.f;

    // Arme de mêlée : sa portée part du bord du corps, et les deux corps se touchent déjà à 2 rayons
    if (weapon->kind == Weapons::WeaponKind::Melee) return weapon->range + 2.f * Character::getRadius();

    // Arme à distance : un peu avant la portée, pour que ses balles arrivent jusqu'à toi
    return weapon->range * 0.9f;
}

bool Bot::sees(const Character& target, const Map& map, const bool smoke) const {
    const sf::Vector2f toTarget = target.getPosition() - getPosition();
    const float distance = length(toTarget);
    if (distance < 1.f) return true;

    if (distance > VIEW_RANGE) return false;                                       // trop loin

    if (distance > FEEL_RANGE) {
        if (dot(facing, toTarget / distance) < VIEW_COS) return false;            // pas devant lui
        if (target.isHidden(map)) return false;                                   // caché dans un buisson
        if (smoke) return false;                                                  // caché par la fumée
    }

    // Un mur entre nous ? castRay donne la distance du premier obstacle
    return Character::castRay(getPosition(), toTarget / distance, distance, map) >= distance;
}

// Choisit un point au hasard, pas trop loin, qu'il peut atteindre en ligne droite
bool Bot::pickPatrolPoint(const Map& map) {
    const sf::Vector2f start = getPosition();

    for (int attempt = 0; attempt < 20; ++attempt) {
        const float angle = randomBetween(0.f, 6.2832f);
        const float distance = randomBetween(2.f, 6.f) * TILE_STEP;
        const sf::Vector2f point = start + sf::Vector2f(std::cos(angle), std::sin(angle)) * distance;

        // On vérifie que son corps entier passe tout le long du trajet (tous les 20 px)
        bool free = true;
        const int steps = static_cast<int>(distance / 20.f);
        for (int i = 1; i <= steps && free; ++i) {
            free = Character::canStandAt(start + (point - start) * (static_cast<float>(i) / steps), map);
        }

        if (free) {
            patrolPoint = point;
            return true;
        }
    }
    return false;
}

float Bot::randomBetween(const float min, const float max) {
    return std::uniform_real_distribution(min, max)(rng);
}

void Bot::changeState(const BotState newState) {
    state = newState;
    timeInState = 0.f;
    hasPatrolPoint = false;
}
