#include "ui/PopupWindow.h"

using namespace std;

PopupWindow::PopupWindow() : PopupWindow(560.f, 210.f, 270.f, 120.f, false) {}

PopupWindow::PopupWindow(float x, float y, float width, float height, bool small)
    : home_(x, y), width_(width), height_(height), barHeight_(small ? 28.f : 34.f), small_(small) {
    reset();
}

void PopupWindow::reset() {
    position_ = home_;
    dragOffset_ = sf::Vector2f();
    open_ = true;
    enabled_ = false;
    dragging_ = false;
    placed_ = false;
    crossed_ = false;
    closeDodges_ = 0;
}

void PopupWindow::setEnabled(bool enabled) {
    if (!enabled) {
        enabled_ = false;
        open_ = false;
        dragging_ = false;
        placed_ = false;
        crossed_ = false;
        return;
    }
    reset();
    enabled_ = true;
}

bool PopupWindow::isEnabled() const { return enabled_; }

sf::FloatRect PopupWindow::getCloseBounds() const {
    // the x jumps to the other corner the first time you go for it
    const float size = barHeight_ - 8.f;
    const float x = closeDodges_ % 2 == 0 ? width_ - size - 6.f : 6.f;
    return sf::FloatRect(position_.x + x, position_.y + 4.f, size, size);
}

sf::FloatRect PopupWindow::getTitleBounds() const {
    return sf::FloatRect(position_.x, position_.y, width_, barHeight_);
}

bool PopupWindow::press(const sf::Vector2f& mouse) {
    if (!enabled_ || !open_) return false;
    if (getCloseBounds().contains(mouse)) {
        // closing doesnt close it, it just switches the box on. obviously.
        if (closeDodges_ < 1) ++closeDodges_;
        else crossed_ = true;
        return true;
    }
    if (getTitleBounds().contains(mouse)) {
        dragging_ = true;
        placed_ = false;
        dragOffset_ = mouse - position_;
        return true;
    }
    const float shown = placed_ ? barHeight_ : height_;
    return sf::FloatRect(position_.x, position_.y, width_, shown).contains(mouse);
}

void PopupWindow::move(const sf::Vector2f& mouse) {
    if (!enabled_ || !open_ || !dragging_) return;
    position_ = mouse - dragOffset_;
    if (position_.x < 0.f) position_.x = 0.f;
    if (position_.x > 960.f - width_) position_.x = 960.f - width_;
    if (position_.y < 170.f) position_.y = 170.f;
    if (position_.y > 420.f) position_.y = 420.f;
}

void PopupWindow::release() {
    if (dragging_) placed_ = true;
    dragging_ = false;
}

void PopupWindow::draw(sf::RenderTarget& target, const GameUI& ui) const {
    if (!enabled_ || !open_) return;
    // a placed window folds into its title bar, so a low bridge doesnt cover the hud
    ui.box(target, position_.x, position_.y, width_, placed_ ? barHeight_ : height_, sf::Color(225, 218, 238));
    ui.box(target, position_.x, position_.y, width_, barHeight_,
           small_ ? sf::Color(60, 110, 150) : sf::Color(100, 65, 150));
    // once the x has dodged to the left corner, the title slides over so they dont overlap
    const float titleX = closeDodges_ % 2 == 1 ? barHeight_ + 6.f : 10.f;
    ui.text(target, small_ ? "notice" : "experience update", position_.x + titleX,
            position_.y + (small_ ? 6.f : 9.f), small_ ? 12 : 14);
    const sf::FloatRect close = getCloseBounds();
    ui.box(target, close.left, close.top, close.width, close.height,
           crossed_ ? sf::Color(90, 160, 110) : sf::Color(190, 60, 95));
    ui.text(target, "x", close.left + close.width * 0.5f - 4.f, close.top + 1.f, small_ ? 13 : 15);
    // hussain: shows you are halfway there after the first press
    if (closeDodges_ > 0 && !crossed_)
        ui.text(target, "1/2", position_.x + width_ - 34.f, position_.y + (small_ ? 7.f : 10.f), 11,
                sf::Color(255, 230, 150));
    if (placed_) return;
    if (small_) {
        ui.text(target, "i might be the one.", position_.x + 10.f, position_.y + 38.f, 12, sf::Color(35, 25, 50));
        ui.text(target, crossed_ ? "x pressed. maybe." : "or i might not.", position_.x + 10.f,
                position_.y + 56.f, 12, sf::Color(65, 45, 85));
        return;
    }
    ui.text(target, "YOUR EXPERIENCE MATTERS", position_.x + 12.f, position_.y + 44.f, 15, sf::Color(35, 25, 50));
    string line = "drag the title bar. trust us.";
    if (crossed_) line = "x pressed. still here though.";
    else if (closeDodges_ > 0) line = "close button working as intended";
    ui.text(target, line, position_.x + 12.f, position_.y + 70.f, 12, sf::Color(65, 45, 85));
    ui.text(target, "one of us holds you up. maybe.", position_.x + 12.f, position_.y + 92.f, 12,
            sf::Color(65, 45, 85));
}

bool PopupWindow::isOpen() const { return enabled_ && open_; }
bool PopupWindow::isCrossed() const { return crossed_; }
bool PopupWindow::isDragging() const { return dragging_; }
bool PopupWindow::isPlatform() const { return enabled_ && open_ && placed_ && !dragging_; }
sf::FloatRect PopupWindow::getPlatformBounds() const {
    return sf::FloatRect(position_.x, position_.y, width_, 12.f);
}
