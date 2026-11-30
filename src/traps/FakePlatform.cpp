#include "traps/FakePlatform.h"
#include "stubs/Player.h"

using namespace std;

FakePlatform::FakePlatform(const Position& pos, float width, float height, float holdDelay, bool lateTrap)
    : Trap(pos, TrapKind::FakePlatform),
      w_(width),
      h_(height),
      startY_(pos.getY()),
      fallen_(false),
      fallTimer_(0.f),
      holdDelay_(holdDelay),
      holdTimer_(0.f),
      lateTrap_(lateTrap),
      standing_(false) {
    shape_.setSize(sf::Vector2f(w_, h_));
    shape_.setFillColor(sf::Color(60, 60, 70));
    shape_.setPosition(pos_.getX(), pos_.getY());
}

bool FakePlatform::hurtsPlayer(const Player& player) const {
    (void)player;
    return false;
}

void FakePlatform::beginFall() {
    if (fallen_) return;
    fallen_ = true;
    fallTimer_ = 0.35f;
    standing_ = false;
}

void FakePlatform::onPlayerTouch(Player& player) {
    if (fallen_ || lateTrap_) return;

    const sf::FloatRect pb = player.getBounds();
    const sf::FloatRect plat = shape_.getGlobalBounds();
    const bool fromAbove = pb.top + pb.height <= plat.top + 12.f;

    if (fromAbove && pb.intersects(plat)) {
        player.landOn(plat.top);
        if (standing_) return;
        standing_ = true;
        if (lateTrap_) return;
        if (holdDelay_ <= 0.f) beginFall();
        else holdTimer_ = holdDelay_;
    }
}

void FakePlatform::watchPlayer(const Player& player, float dt) {
    (void)dt;
    if (!lateTrap_ || fallen_) return;

    const sf::FloatRect pb = player.getBounds();
    const float px = pb.left + pb.width * 0.5f;
    const float rightEdge = pos_.getX() + w_;
    const bool passed = px > rightEdge + 6.f;
    const bool wasSupported = standing_ || pb.top + pb.height <= startY_ + 14.f;
    if (wasSupported && passed) beginFall();
}

void FakePlatform::update(float dt) {
    if (standing_ && holdTimer_ > 0.f) {
        holdTimer_ -= dt;
        if (holdTimer_ <= 0.f) beginFall();
    }
    if (fallen_ && fallTimer_ > 0.f) {
        fallTimer_ -= dt;
        pos_.setY(pos_.getY() + 420.f * dt);
        shape_.setPosition(pos_.getX(), pos_.getY());
    }
}

void FakePlatform::draw(sf::RenderTarget& target) const {
    if (fallen_ && fallTimer_ <= 0.f) return;
    sf::RectangleShape floor = shape_;
    if (startY_ == 480.f) floor.setSize(sf::Vector2f(w_, 40.f));
    target.draw(floor);
}

void FakePlatform::reset() {
    fallen_ = false;
    fallTimer_ = 0.f;
    holdTimer_ = 0.f;
    standing_ = false;
    active_ = true;
    pos_.setY(startY_);
    shape_.setPosition(pos_.getX(), pos_.getY());
}

bool FakePlatform::isFallen() const { return fallen_; }

bool FakePlatform::holdsPlayer() const {
    if (fallen_) return false;
    if (holdTimer_ > 0.f) return true;
    return !fallen_;
}