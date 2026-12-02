#include "traps/BoulderTrap.h"
#include "stubs/Player.h"

#include <cmath>

using namespace std;

namespace {
const float kSize = 56.f;
const float kTopY = 66.f;      // just under the hud bar
const float kFloorY = 480.f;
const float kGravity = 1200.f;
const float kSpeedUpTime = 2.f; // seconds to go from start speed to max speed
const float kRumbleTime = 1.2f; // shakes this long before it drops
}

BoulderTrap::BoulderTrap(float dropX, float dropDelay, float startSpeed, float maxSpeed, float stopX, float triggerX,
                         bool showWhileWaiting)
    : Trap(Position(dropX, kTopY), TrapKind::Boulder),
      dropX_(dropX),
      dropDelay_(dropDelay),
      startSpeed_(startSpeed),
      maxSpeed_(maxSpeed),
      stopX_(stopX),
      triggerX_(triggerX),
      showWhileWaiting_(showWhileWaiting),
      triggered_(false),
      timer_(0.f),
      speed_(startSpeed),
      fallSpeed_(0.f),
      spin_(0.f),
      stage_(Stage::Waiting) {
    shape_.setSize(sf::Vector2f(kSize, kSize));
    reset();
}

bool BoulderTrap::hurtsPlayer(const Player& player) const {
    if (!active_ || stage_ == Stage::Waiting || stage_ == Stage::Gone) return false;
    // a bit smaller than the box so the corners of the circle dont kill you
    const sf::FloatRect b = getBounds();
    const sf::FloatRect core(b.left + 6.f, b.top + 6.f, b.width - 12.f, b.height - 12.f);
    return player.getBounds().intersects(core);
}

void BoulderTrap::watchPlayer(const Player& player, float dt) {
    (void)dt;
    if (triggered_ || triggerX_ < 0.f) return;
    const sf::FloatRect pb = player.getBounds();
    if (pb.left + pb.width * 0.5f > triggerX_) triggered_ = true;
}

void BoulderTrap::update(float dt) {
    if (!active_ || dt <= 0.f) return;
    if (stage_ == Stage::Waiting) {
        if (triggerX_ < 0.f) triggered_ = true;
        if (triggered_) timer_ += dt;
        if (timer_ >= dropDelay_) {
            stage_ = Stage::Falling;
            fallSpeed_ = 0.f;
        }
    } else if (stage_ == Stage::Falling) {
        // ignores ledges on purpose, it only cares about the real floor
        fallSpeed_ += kGravity * dt;
        pos_.setY(pos_.getY() + fallSpeed_ * dt);
        if (pos_.getY() >= kFloorY - kSize) {
            pos_.setY(kFloorY - kSize);
            stage_ = Stage::Rolling;
            speed_ = startSpeed_;
        }
    } else if (stage_ == Stage::Rolling) {
        speed_ += (maxSpeed_ - startSpeed_) / kSpeedUpTime * dt;
        if (speed_ > maxSpeed_) speed_ = maxSpeed_;
        pos_.setX(pos_.getX() + speed_ * dt);
        spin_ += speed_ * dt / (kSize * 0.5f);
        // middle of the boulder went past the edge, so it drops away
        if (pos_.getX() + kSize * 0.5f > stopX_) {
            stage_ = Stage::Dropping;
            fallSpeed_ = 0.f;
        }
    } else if (stage_ == Stage::Dropping) {
        fallSpeed_ += kGravity * dt;
        pos_.setX(pos_.getX() + speed_ * dt);
        pos_.setY(pos_.getY() + fallSpeed_ * dt);
        if (pos_.getY() > 560.f) {
            stage_ = Stage::Gone;
            active_ = false;
        }
    }
    shape_.setPosition(pos_.getX(), pos_.getY());
}

void BoulderTrap::draw(sf::RenderTarget& target) const {
    if (!active_ || stage_ == Stage::Gone) return;
    float x = pos_.getX();
    const float y = pos_.getY();
    if (stage_ == Stage::Waiting) {
        // hidden ones only peek out and rumble right before they drop
        const bool rumbling = triggered_ && dropDelay_ - timer_ <= kRumbleTime;
        if (!showWhileWaiting_ && !rumbling) return;
        if (rumbling) x += sin(timer_ * 60.f) * 3.f;
        for (int i = 0; i < 5 && rumbling; ++i) {
            sf::RectangleShape dust(sf::Vector2f(4.f, 4.f));
            dust.setPosition(x + 6.f + i * 11.f, y + kSize + fmod(timer_ * 90.f + i * 17.f, 40.f));
            dust.setFillColor(sf::Color(150, 130, 110, 180));
            target.draw(dust);
        }
    }
    const float r = kSize * 0.5f;
    sf::CircleShape rock(r);
    rock.setPosition(x, y);
    rock.setFillColor(sf::Color(118, 104, 92));
    rock.setOutlineThickness(-4.f);
    rock.setOutlineColor(sf::Color(70, 60, 54));
    target.draw(rock);
    // a dark notch going round so you can see it rolling
    sf::RectangleShape notch(sf::Vector2f(12.f, 8.f));
    notch.setOrigin(6.f, 4.f);
    notch.setPosition(x + r + cos(spin_) * r * 0.55f, y + r + sin(spin_) * r * 0.55f);
    notch.setRotation(spin_ * 57.3f);
    notch.setFillColor(sf::Color(60, 50, 46));
    target.draw(notch);
    sf::RectangleShape crack(sf::Vector2f(8.f, 6.f));
    crack.setPosition(x + r + cos(spin_ + 2.6f) * r * 0.45f - 4.f, y + r + sin(spin_ + 2.6f) * r * 0.45f - 3.f);
    crack.setFillColor(sf::Color(86, 74, 66));
    target.draw(crack);
}

void BoulderTrap::reset() {
    active_ = true;
    triggered_ = triggerX_ < 0.f;
    timer_ = 0.f;
    speed_ = startSpeed_;
    fallSpeed_ = 0.f;
    spin_ = 0.f;
    stage_ = Stage::Waiting;
    pos_ = Position(dropX_, kTopY);
    shape_.setPosition(pos_.getX(), pos_.getY());
}

bool BoulderTrap::isWaiting() const { return stage_ == Stage::Waiting; }
bool BoulderTrap::isRolling() const { return stage_ == Stage::Rolling; }
bool BoulderTrap::isGone() const { return stage_ == Stage::Gone; }
