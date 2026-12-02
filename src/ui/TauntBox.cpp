#include "ui/TauntBox.h"

using namespace std;

namespace {
const float kHomeX = 250.f;
const float kHomeY = 66.f;
// box can go almost anywhere, just not off screen or under the floor
const float kMinY = 62.f;
const float kMaxY = 404.f;
}

const float TauntBox::WIDTH = 460.f;
const float TauntBox::HEIGHT = 54.f;

TauntBox::TauntBox() : timer_(0.f), draggable_(false), dragging_(false) { reset(); }

void TauntBox::reset() {
    position_ = sf::Vector2f(kHomeX, kHomeY);
    dragOffset_ = sf::Vector2f();
    dragging_ = false;
}

void TauntBox::show(const string& words, float seconds) {
    message_ = words;
    timer_ = seconds;
}

void TauntBox::update(float dt) {
    if (timer_ > 0.f) timer_ -= dt;
}

void TauntBox::setDraggable(bool on) {
    draggable_ = on;
    if (!on) reset();
}

bool TauntBox::isDraggable() const { return draggable_; }

bool TauntBox::press(const sf::Vector2f& mouse) {
    if (!draggable_ || !getBounds().contains(mouse)) return false;
    dragging_ = true;
    dragOffset_ = mouse - position_;
    return true;
}

void TauntBox::move(const sf::Vector2f& mouse) {
    if (!dragging_) return;
    placeAt(mouse.x - dragOffset_.x, mouse.y - dragOffset_.y);
}

void TauntBox::release() { dragging_ = false; }

void TauntBox::placeAt(float x, float y) {
    if (x < 0.f) x = 0.f;
    if (x > 960.f - WIDTH) x = 960.f - WIDTH;
    if (y < kMinY) y = kMinY;
    if (y > kMaxY) y = kMaxY;
    position_ = sf::Vector2f(x, y);
}

bool TauntBox::isVisible() const { return draggable_ || timer_ > 0.f; }
bool TauntBox::isDragging() const { return dragging_; }
const string& TauntBox::getMessage() const { return message_; }

sf::FloatRect TauntBox::getBounds() const {
    return sf::FloatRect(position_.x, position_.y, WIDTH, HEIGHT);
}

void TauntBox::draw(sf::RenderTarget& target, const GameUI& ui, bool annoyed) const {
    if (!isVisible()) return;
    const float x = position_.x;
    const float y = position_.y;
    ui.box(target, x + 4.f, y + 4.f, WIDTH, HEIGHT, sf::Color(8, 6, 14, 160));
    ui.box(target, x, y, WIDTH, HEIGHT, dragging_ ? sf::Color(70, 52, 96, 245) : sf::Color(38, 29, 53, 240));
    ui.box(target, x, y, WIDTH, 3.f, annoyed ? sf::Color(255, 110, 130) : sf::Color(160, 120, 230));
    ui.monitor(target, x + 8.f, y + 6.f, annoyed);
    // long taunts wrap onto a second smaller line so they stay inside the box
    const string words = "dev: " + message_;
    if (words.size() <= 44) {
        ui.text(target, words, x + 66.f, y + 17.f, 14);
    } else {
        string::size_type cut = words.rfind(' ', 52);
        if (cut == string::npos || cut < 10) cut = 52;
        ui.text(target, words.substr(0, cut), x + 66.f, y + 9.f, 12);
        string rest = words.substr(cut);
        if (!rest.empty() && rest[0] == ' ') rest = rest.substr(1);
        if (rest.size() > 52) rest = rest.substr(0, 49) + "...";
        ui.text(target, rest, x + 66.f, y + 27.f, 12);
    }
    if (draggable_ && !dragging_)
        ui.text(target, "(drag me)", x + WIDTH - 70.f, y + HEIGHT + 3.f, 10, sf::Color(190, 170, 220));
}
