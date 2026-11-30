#pragma once

#include "traps/Trap.h"

using namespace std;

class SpikeTrap : public Trap {
public:
    SpikeTrap(const Position& pos, float moveDistance, float speed, float popRange = 0.f, float popDelay = 0.f);

    bool hurtsPlayer(const Player& player) const override;
    void watchPlayer(const Player& player, float dt) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;
    void reset() override;

private:
    float startX_;
    float startY_;
    float moveDistance_;
    float speed_;
    float t_;
    float popRange_;
    float popDelay_;
    float popTimer_;
    bool popped_;
};