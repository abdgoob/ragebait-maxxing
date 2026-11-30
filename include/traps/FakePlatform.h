#pragma once

#include "traps/Trap.h"

using namespace std;

class FakePlatform : public Trap {
public:
    FakePlatform(const Position& pos, float width, float height, float holdDelay = 0.f, bool lateTrap = false);

    bool hurtsPlayer(const Player& player) const override;
    void onPlayerTouch(Player& player) override;
    void watchPlayer(const Player& player, float dt) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;
    void reset() override;
    bool holdsPlayer() const override;

    bool isFallen() const;

private:
    void beginFall();
    float w_;
    float h_;
    float startY_;
    bool fallen_;
    float fallTimer_;
    float holdDelay_;
    float holdTimer_;
    bool lateTrap_;
    bool standing_;
};