#pragma once

#include "traps/Trap.h"

using namespace std;

// hussain: drops in from the top behind you, lands, then rolls right and chases you
// falls away once it rolls past stopX (a pit edge or the end of the screen)
class BoulderTrap : public Trap {
public:
    // triggerX below 0 means the countdown starts straight away
    // showWhileWaiting keeps it hanging visibly at the top until it drops
    BoulderTrap(float dropX, float dropDelay, float startSpeed, float maxSpeed, float stopX, float triggerX = -1.f,
                bool showWhileWaiting = false);

    bool hurtsPlayer(const Player& player) const override;
    void watchPlayer(const Player& player, float dt) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;
    void reset() override;

    bool isWaiting() const;
    bool isRolling() const;
    bool isGone() const;

private:
    enum class Stage { Waiting, Falling, Rolling, Dropping, Gone };

    float dropX_;
    float dropDelay_;
    float startSpeed_;
    float maxSpeed_;
    float stopX_;
    float triggerX_;
    bool showWhileWaiting_;
    bool triggered_;
    float timer_;
    float speed_;
    float fallSpeed_;
    float spin_;
    Stage stage_;
};
