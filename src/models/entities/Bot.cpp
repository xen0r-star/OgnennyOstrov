#include "models/entities/Bot.h"

#include "core/Config.h"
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

Bot::Bot(const unsigned int seed) : rng(seed) {
    body.setWeapon(weaponIndex(Weapons::PISTOL));
}

// ---------- Le chef d'orchestre : percevoir, décider, agir ----------
void Bot::update(const sf::Time dt, const Prisoner& target, const Map& map, const bool smoke) {
    const float seconds = dt.asSeconds();
    timeInState += seconds;
    trigger = false;

    // 1. PERCEVOIR
    const bool seen = sees(target, map, smoke);
    if (seen) lastSeen = target.getPosition();
    const float distance = length(target.getPosition() - body.getPosition());

    // 2 + 3. DÉCIDER ET AGIR
    switch (state) {
        case BotState::Patrol:
            if (seen) changeState(BotState::Suspicious);
            else patrol(seconds, map);
            break;
        case BotState::Suspicious: suspicious(seen);                  break;
        case BotState::Chase:      chase(seen, distance);             break;
        case BotState::Shoot:      shoot(seconds, seen, distance);    break;
        case BotState::Search:     search(seen);                      break;
    }

    // Le corps fait le reste, comme pour le joueur : murs, cadence de tir, munitions, rechargement
    body.setAimDirection(facing);
    body.setTrigger(trigger);
    body.update(dt, map);
}

void Bot::alert(const sf::Vector2f position) {
    lastSeen = position;
    if (state == BotState::Patrol || state == BotState::Suspicious) changeState(BotState::Search);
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
    const bool arrived = length(patrolPoint - body.getPosition()) < 10.f;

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
    stop();
    lookAt(lastSeen);   // il te vise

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

// ---------- Les outils ----------
void Bot::moveTowards(const sf::Vector2f point, const float speedFactor) {
    if (length(point - body.getPosition()) < 10.f) { stop(); return; }

    lookAt(point);
    body.setDirection(facing * speedFactor);   // direction plus courte = il va moins vite
}

void Bot::lookAt(const sf::Vector2f point) {
    const sf::Vector2f toPoint = point - body.getPosition();
    const float l = length(toPoint);
    if (l > 0.001f) facing = toPoint / l;   // s'il est pile dessus, il garde sa direction
}

void Bot::stop() {
    body.setDirection({0.f, 0.f});
}

// Il s'arrête pour tirer un peu avant la portée de son arme, pour que ses balles arrivent jusqu'à toi
float Bot::shootRange() const {
    const Weapons::Weapon* weapon = body.getWeaponType();
    return weapon != nullptr ? weapon->range * 0.9f : 0.f;
}

bool Bot::sees(const Prisoner& target, const Map& map, const bool smoke) const {
    const sf::Vector2f toTarget = target.getPosition() - body.getPosition();
    const float distance = length(toTarget);
    if (distance < 1.f) return true;

    if (distance > VIEW_RANGE) return false;                                       // trop loin

    if (distance > FEEL_RANGE) {
        if (dot(facing, toTarget / distance) < VIEW_COS) return false;            // pas devant lui
        if (target.isHidden(map)) return false;                                   // caché dans un buisson
        if (smoke) return false;                                                  // caché par la fumée
    }

    // Un mur entre nous ? castRay donne la distance du premier obstacle
    return Prisoner::castRay(body.getPosition(), toTarget / distance, distance, map) >= distance;
}

// Choisit un point au hasard, pas trop loin, qu'il peut atteindre en ligne droite
bool Bot::pickPatrolPoint(const Map& map) {
    const sf::Vector2f start = body.getPosition();

    for (int attempt = 0; attempt < 20; ++attempt) {
        const float angle = randomBetween(0.f, 6.2832f);
        const float distance = randomBetween(2.f, 6.f) * TILE_STEP;
        const sf::Vector2f point = start + sf::Vector2f(std::cos(angle), std::sin(angle)) * distance;

        // On vérifie que son corps entier passe tout le long du trajet (tous les 20 px)
        bool free = true;
        const int steps = static_cast<int>(distance / 20.f);
        for (int i = 1; i <= steps && free; ++i) {
            free = Prisoner::canStandAt(start + (point - start) * (static_cast<float>(i) / steps), map);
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
