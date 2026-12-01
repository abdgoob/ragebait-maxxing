#include "ui/GameUI.h"
#include <cmath>
#include <iostream>

using namespace std;

GameUI::GameUI() : GameUI("assets/") {}

GameUI::GameUI(const string& assetFolder) : ready_(false), mouse_(-1.f, -1.f) {
    ready_ = font_.loadFromFile(assetFolder + "fonts/DejaVuSansMono.ttf");
    if (!ready_) cerr << "couldnt load the font, keep assets next to the game\n";
}

bool GameUI::isReady() const { return ready_; }
void GameUI::setMouse(const sf::Vector2f& mouse) { mouse_ = mouse; }

void GameUI::box(sf::RenderTarget& target, float x, float y, float w, float h,
                 const sf::Color& color) const {
    sf::RectangleShape shape(sf::Vector2f(w, h));
    shape.setPosition(x, y);
    shape.setFillColor(color);
    target.draw(shape);
}

void GameUI::text(sf::RenderTarget& target, const string& words, float x, float y,
                  unsigned int size, const sf::Color& color) const {
    if (!ready_) return;
    sf::Text label(words, font_, size);
    label.setPosition(x, y);
    label.setFillColor(color);
    target.draw(label);
}

void GameUI::button(sf::RenderTarget& target, const string& words, float x, float y,
                    float w, float h) const {
    const bool over = sf::FloatRect(x, y, w, h).contains(mouse_);
    box(target, x, y, w, h, over ? sf::Color(110, 80, 160) : sf::Color(65, 48, 95));
    text(target, words, x + 18.f, y + 12.f, 16);
}

void GameUI::shade(sf::RenderTarget& target) const {
    box(target, 0.f, 0.f, 960.f, 540.f, sf::Color(12, 10, 20, 225));
}

void GameUI::monitor(sf::RenderTarget& target, float x, float y, bool annoyed) const {
    box(target, x, y, 48.f, 36.f, sf::Color(95, 78, 130));
    box(target, x + 4.f, y + 4.f, 40.f, 28.f, sf::Color(25, 22, 35));
    const sf::Color face = annoyed ? sf::Color(255, 110, 130) : sf::Color(120, 240, 190);
    box(target, x + 12.f, y + 11.f, 5.f, annoyed ? 3.f : 6.f, face);
    box(target, x + 31.f, y + 11.f, 5.f, annoyed ? 3.f : 6.f, face);
    box(target, x + 18.f, y + 24.f, 12.f, 2.f, face);
    box(target, x + 20.f, y + 36.f, 8.f, 5.f, sf::Color(95, 78, 130));
}

void GameUI::centeredText(sf::RenderTarget& target, const string& words, float x, float y,
                          unsigned int size, const sf::Color& color) const {
    if (!ready_) return;
    sf::Text label(words, font_, size);
    const sf::FloatRect bounds = label.getLocalBounds();
    label.setPosition(x - bounds.left - bounds.width * 0.5f, y - bounds.top);
    label.setFillColor(color);
    target.draw(label);
}

void GameUI::menuBackdrop(sf::RenderTarget& target) const {
    menuBackdrop(target, 0.f);
}

void GameUI::menuBackdrop(sf::RenderTarget& target, float time) const {
    // codedex meadow home screen, same boxes as the chapter 1 land
    for (int band = 0; band < 36; ++band) {
        const float t = band / 35.f;
        box(target, 0, static_cast<float>(band * 10), 960, 10,
            sf::Color(static_cast<sf::Uint8>(70 + t * 110),
                      static_cast<sf::Uint8>(188 + t * 40),
                      static_cast<sf::Uint8>(236 + t * 16)));
    }
    box(target, 740, 56, 52, 52, sf::Color(255, 236, 140));
    const float drift = fmod(time * 20.f, 1080.f) - 80.f;
    for (int c = 0; c < 4; ++c) {
        const float x = drift + c * 250.f;
        box(target, x + 16, 64, 52, 16, sf::Color::White);
        box(target, x, 76, 84, 18, sf::Color::White);
        box(target, x + 28, 54, 28, 14, sf::Color(230, 246, 255));
    }
    for (int i = 0; i < 5; ++i) {
        box(target, i * 210.f - 30.f, 210, 170, 90, sf::Color(40, 110, 108));
        box(target, i * 210.f + 20.f, 180, 90, 50, sf::Color(32, 94, 96));
    }
    box(target, 0, 300, 960, 240, sf::Color(78, 176, 86));
    box(target, 0, 360, 960, 180, sf::Color(52, 140, 70));
    const int pines[6] = {30, 120, 760, 840, 900, 200};
    for (int i = 0; i < 6; ++i) {
        const float x = static_cast<float>(pines[i]);
        box(target, x + 14, 318, 10, 24, sf::Color(86, 58, 42));
        box(target, x, 300, 38, 20, sf::Color(18, 78, 48));
        box(target, x + 6, 284, 26, 18, sf::Color(28, 110, 62));
        box(target, x + 12, 270, 14, 16, sf::Color(54, 150, 78));
    }
    for (int i = 0; i < 18; ++i) {
        const float sway = sin(time * 2.2f + i) * 2.f;
        box(target, 40.f + i * 50.f, 430.f + sway, 8, 8, sf::Color(236, 118, 168));
    }
    box(target, 0, 500, 960, 40, sf::Color(28, 72, 48));
}

void GameUI::menuButton(sf::RenderTarget& target, const string& words, const string& key,
                        float x, float y, float w, float h, bool primary) const {
    const bool over = sf::FloatRect(x, y, w, h).contains(mouse_);
    const sf::Color edge = primary ? sf::Color(103, 234, 194) : sf::Color(114, 133, 160);
    const sf::Color face = primary ? (over ? sf::Color(52, 119, 111) : sf::Color(34, 83, 83)) :
        (over ? sf::Color(66, 76, 106) : sf::Color(39, 49, 72));
    // stepped corners and a bevel, like a chunky platform tile
    box(target, x + 4, y + 6, w - 8, h, sf::Color(7, 16, 28));
    box(target, x + 4, y, w - 8, h, edge);
    box(target, x, y + 4, w, h - 8, edge);
    box(target, x + 4, y + 4, w - 8, h - 8, face);
    box(target, x + 8, y + h - 7, w - 16, 3, sf::Color(20, 31, 47));
    box(target, x + 12, y + 10, 28, h - 20, sf::Color(13, 30, 42));
    centeredText(target, key, x + 26, y + 16, 12, edge);
    centeredText(target, words, x + w * 0.5f + 4, y + 13, 19,
                 primary ? sf::Color(206, 255, 231) : sf::Color(222, 229, 239));
    text(target, over ? ">>" : ">", x + w - 36, y + 14, 16, edge);
}
