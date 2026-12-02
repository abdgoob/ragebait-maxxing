#pragma once
#include <SFML/Graphics.hpp>
class Player;

// hussain: the final fight
// beams lock on and follow you, only the dragged taunt box can block them
// then the build glitches to black and the developer shows up in person
enum class BossPhase { Beams, Glitch, Fight, Outro, Done };

class DeveloperBoss {
public:
    static const int MAX_SHOTS = 6;

    DeveloperBoss();
    void reset();
    void update(float dt, Player& player);
    void update(float dt, Player& player, bool shieldOn, const sf::FloatRect& shield);
    void draw(sf::RenderTarget& target) const;

    BossPhase getPhase() const;
    bool isDefeated() const;
    // 0 to 1 through the current timed phase
    float getPhaseProgress() const;
    float getWarningX() const;
    bool isFiring() const;
    int getBlocks() const;
    // true once after every blocked beam, game uses it to change the dev's mood
    bool takeBlocked();
    // beams fired so far, the first 4 can be dodged
    int getStrikes() const;
    // true once when the beam stops being dodgeable
    bool takeLockedOn();

    bool isShotActive(int i) const;
    sf::FloatRect getShotBounds(int i) const;
    const char* getShotText(int i) const;
    sf::FloatRect getDevBounds() const;

private:
    BossPhase phase_;
    float phaseTime_;
    float attackTime_;
    float warningX_;
    float blink_;
    int strikes_;
    bool lockedFlag_;
    bool fired_;
    float blockedY_;
    int blocks_;
    bool blockedFlag_;
    bool defeated_;
    float devX_;
    float walkDir_;
    float shotTimer_;
    int nextShot_;
    bool shotOn_[MAX_SHOTS];
    float shotX_[MAX_SHOTS];
    float shotDir_[MAX_SHOTS];
    int shotText_[MAX_SHOTS];

    void updateBeams(float dt, Player& player, bool shieldOn, const sf::FloatRect& shield);
    void updateFight(float dt, Player& player);
    void fireShot();
    void drawBeams(sf::RenderTarget& target) const;
    void drawDev(sf::RenderTarget& target, float breakup) const;
};
