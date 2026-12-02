#pragma once

#include "ui/GameUI.h"

using namespace std;

// hussain: the developer's message box near the top of the screen
// in the final chapter you can grab it and hold it over your head as a shield
class TauntBox {
public:
    static const float WIDTH;
    static const float HEIGHT;

    TauntBox();
    void reset();
    void show(const string& words, float seconds);
    void update(float dt);
    void draw(sf::RenderTarget& target, const GameUI& ui, bool annoyed) const;

    void setDraggable(bool on);
    bool isDraggable() const;
    bool press(const sf::Vector2f& mouse);
    void move(const sf::Vector2f& mouse);
    void release();
    // used by tests to drop the box somewhere without a mouse
    void placeAt(float x, float y);

    bool isVisible() const;
    bool isDragging() const;
    const string& getMessage() const;
    sf::FloatRect getBounds() const;

private:
    string message_;
    float timer_;
    sf::Vector2f position_;
    sf::Vector2f dragOffset_;
    bool draggable_;
    bool dragging_;
};
