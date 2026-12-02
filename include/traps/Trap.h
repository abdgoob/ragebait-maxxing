#pragma once

#include "core/GameObject.h"

using namespace std;

class Player;

enum class TrapKind {
    Spike,
    FakePlatform,
    ControlSwap,
    Boulder
};

// base trap, each type does its own annoying thing

class Trap : public GameObject {
public:
    Trap(const Position& pos, TrapKind kind);
    ~Trap() override;

    TrapKind getKind() const;
    bool isActive() const;
    void setActive(bool on);
    void setFillColor(const sf::Color& color);

    virtual bool hurtsPlayer(const Player& player) const = 0;
    virtual void onPlayerTouch(Player& player);
  // proximity spikes and similar junk watch you even before you touch them
    virtual void watchPlayer(const Player& player, float dt);
    virtual bool holdsPlayer() const;
    virtual void reset();

    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    sf::FloatRect getBounds() const;

protected:
    TrapKind kind_;
    bool active_;
    sf::RectangleShape shape_;
};