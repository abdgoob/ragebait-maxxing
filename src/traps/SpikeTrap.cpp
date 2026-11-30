#include "traps/SpikeTrap.h"
#include "stubs/Player.h"

#include <cmath>

using namespace std;

SpikeTrap::SpikeTrap(const Position& pos, float moveDistance, float speed, float popRange, float popDelay)
    : Trap(pos, TrapKind::Spike),
      startX_(pos.getX()),
      startY_(pos.getY()),
      moveDistance_(moveDistance),
      speed_(speed),
      t_(0.f),
      popRange_(popRange),
      popDelay_(popDelay),
      popTimer_(0.f),
      popped_(popRange_ <= 0.f) {
    shape_.setFillColor(sf::Color(210, 40, 70));
    shape_.setSize(sf::Vector2f(56.f, 24.f));
    if (popRange_ > 0.f) {
        // buried in the floor until you get confident walking past
        pos_.setY(startY_ + 22.f);
        popped_ = false;
    }
    shape_.setPosition(pos_.getX(), pos_.getY());
}

bool SpikeTrap::hurtsPlayer(const Player& player) const {
    if (!active_ || !popped_) return false;
    return player.getBounds().intersects(shape_.getGlobalBounds());
}

void SpikeTrap::watchPlayer(const Player& player, float dt) {
    if (popRange_ <= 0.f || popped_ || !active_) return;

    const sf::FloatRect pb = player.getBounds();
    const float feetY = pb.top + pb.height;
    if (feetY < 455.f || feetY > 492.f) return;

    const float px = pb.left + pb.width * 0.5f;
    const float sx = startX_ + 28.f;
    if (fabs(px - sx) > popRange_) {
        popTimer_ = 0.f;
        return;
    }

    popTimer_ += dt;
    if (popTimer_ >= popDelay_) {
        popped_ = true;
        pos_.setY(startY_);
        shape_.setPosition(pos_.getX(), pos_.getY());
    }
}

void SpikeTrap::update(float dt) {
    t_ += dt;
    if (moveDistance_ > 0.f && popped_) {
        pos_.setX(startX_ + sin(t_ * speed_) * moveDistance_);
    }
    if (popped_) pos_.setY(startY_);
    shape_.setPosition(pos_.getX(), pos_.getY());
}

void SpikeTrap::draw(sf::RenderTarget& target) const {
    if (!active_) return;
    if (popRange_ > 0.f && !popped_) {
        // innocent ground fleck, not a red murder rectangle
        sf::RectangleShape seam(sf::Vector2f(56.f, 3.f));
        seam.setPosition(startX_, startY_ + 34.f);
        seam.setFillColor(sf::Color(48, 48, 56));
        target.draw(seam);
        return;
    }
    if (assets_ && assets_->draw(target, Art::Spike, getBounds())) return;

    const float w = 56.f;
    const int n = 4;
    const float tooth = w / n;
    for (int i = 0; i < n; ++i) {
        sf::ConvexShape tri;
        tri.setPointCount(3);
        const float x = pos_.getX() + i * tooth;
        const float y = pos_.getY();
        tri.setPoint(0, sf::Vector2f(x, y + 24.f));
        tri.setPoint(1, sf::Vector2f(x + tooth, y + 24.f));
        tri.setPoint(2, sf::Vector2f(x + tooth * 0.5f, y));
        tri.setFillColor(sf::Color(230, 55, 80));
        target.draw(tri);
    }
}

void SpikeTrap::reset() {
    t_ = 0.f;
  popTimer_ = 0.f;
    pos_.setX(startX_);
    if (popRange_ > 0.f) {
        popped_ = false;
        pos_.setY(startY_ + 22.f);
    } else {
        popped_ = true;
        pos_.setY(startY_);
    }
    active_ = true;
    shape_.setPosition(pos_.getX(), pos_.getY());
}