#pragma once

#include "ui/GameUI.h"

using namespace std;

// chapter 5 interaction, level code can use the dropped window as a platform
// hussain: there are two of these now, a big one and a small one
// a box only counts once its x has been pressed, the x dodges your first click
class PopupWindow {
public:
    PopupWindow();
    PopupWindow(float x, float y, float width, float height, bool small);
    void setEnabled(bool enabled);
    bool isEnabled() const;
    void reset();
    bool press(const sf::Vector2f& mouse);
    void move(const sf::Vector2f& mouse);
    void release();
    void draw(sf::RenderTarget& target, const GameUI& ui) const;

    bool isOpen() const;
    bool isCrossed() const;
    bool isDragging() const;
    // dropped somewhere, game still decides if this one is the box that works
    bool isPlatform() const;
    sf::FloatRect getPlatformBounds() const;
    sf::FloatRect getCloseBounds() const;
    sf::FloatRect getTitleBounds() const;

private:
    sf::Vector2f home_;
    sf::Vector2f position_;
    sf::Vector2f dragOffset_;
    float width_;
    float height_;
    float barHeight_;
    bool small_;
    bool open_;
    bool enabled_;
    bool dragging_;
    bool placed_;
    bool crossed_;
    int closeDodges_;
};
