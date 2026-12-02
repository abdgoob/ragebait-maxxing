#include "stubs/Level.h"
#include "developer/DeveloperDirector.h"
#include "patches/PatchManager.h"
#include "stubs/Player.h"
#include "traps/TrapFactory.h"
#include "patches/ControlPatch.h"

#include <cmath>

using namespace std;

namespace {
// sfml only counts a hit when boxes overlap, just touching the top edge isnt enough
// so standing on a fake floor sinks the feet 1px in and the trap actually notices you
const float kStandSink = 1.f;
const float kScreenWidth = 960.f;
// how much slack we give when deciding which side of a block you came from
const float kSideSlack = 1.5f;
// fake exit prank gets a readable beat before spikes and holes wake up
const float kBetrayalWarn = 0.75f;
const int kPixel = 8;

void sceneryBox(sf::RenderTarget& target, float x, float y, float w, float h, sf::Color color) {
    sf::RectangleShape shape(sf::Vector2f(w, h));
    shape.setPosition(x, y);
    shape.setFillColor(color);
    target.draw(shape);
}

void pixelTile(sf::RenderTarget& target, int gx, int gy, int gw, int gh, sf::Color color) {
    sceneryBox(target, static_cast<float>(gx * kPixel), static_cast<float>(gy * kPixel),
               static_cast<float>(gw * kPixel), static_cast<float>(gh * kPixel), color);
}

void drawCodedexSkyBand(sf::RenderTarget& target, sf::Color top, sf::Color bottom) {
    for (int band = 0; band < 40; ++band) {
        const float t = band / 39.f;
        sf::Color c(
            static_cast<sf::Uint8>(top.r + (bottom.r - top.r) * t),
            static_cast<sf::Uint8>(top.g + (bottom.g - top.g) * t),
            static_cast<sf::Uint8>(top.b + (bottom.b - top.b) * t));
        pixelTile(target, 0, band, 120, 1, c);
    }
}

void drawPuffCloud(sf::RenderTarget& target, float x, float y, sf::Color cloud) {
    sceneryBox(target, x + 16, y, 48, 16, cloud);
    sceneryBox(target, x, y + 10, 80, 18, cloud);
    sceneryBox(target, x + 28, y - 8, 28, 14, cloud);
    sceneryBox(target, x + 8, y + 6, 20, 12, cloud);
}

void drawPine(sf::RenderTarget& target, float x, float y, sf::Color dark, sf::Color mid, sf::Color light) {
    sceneryBox(target, x + 14, y + 52, 10, 22, sf::Color(86, 58, 42));
    sceneryBox(target, x, y + 36, 38, 18, dark);
    sceneryBox(target, x + 6, y + 20, 26, 18, mid);
    sceneryBox(target, x + 12, y + 4, 14, 18, light);
}

void drawFlower(sf::RenderTarget& target, float x, float y, float sway, sf::Color petal) {
    sceneryBox(target, x + 3, y + 6 + sway, 3, 14, sf::Color(46, 120, 58));
    sceneryBox(target, x, y + sway, 10, 8, petal);
    sceneryBox(target, x + 3, y + 2 + sway, 4, 4, sf::Color(255, 228, 120));
}

void drawBird(sf::RenderTarget& target, float x, float y, bool flap) {
    sceneryBox(target, x, y, 6, 3, sf::Color(40, 48, 62));
    sceneryBox(target, x - 8, y + (flap ? -4.f : 2.f), 8, 3, sf::Color(40, 48, 62));
    sceneryBox(target, x + 6, y + (flap ? -4.f : 2.f), 8, 3, sf::Color(40, 48, 62));
}

void drawCrtBuddy(sf::RenderTarget& target, float x, float y) {
    sceneryBox(target, x + 4, y + 4, 56, 48, sf::Color(28, 30, 40));
    sceneryBox(target, x, y, 64, 52, sf::Color(70, 74, 90));
    sceneryBox(target, x + 8, y + 8, 48, 32, sf::Color(120, 236, 214));
    sceneryBox(target, x + 16, y + 16, 6, 8, sf::Color(32, 48, 58));
    sceneryBox(target, x + 40, y + 16, 6, 8, sf::Color(32, 48, 58));
    sceneryBox(target, x + 20, y + 28, 24, 4, sf::Color(32, 48, 58));
    sceneryBox(target, x + 24, y + 24, 16, 4, sf::Color(32, 48, 58));
    sceneryBox(target, x + 28, y - 14, 4, 14, sf::Color(70, 74, 90));
    sceneryBox(target, x + 24, y - 22, 12, 8, sf::Color(236, 128, 176));
    sceneryBox(target, x + 18, y - 18, 8, 6, sf::Color(236, 128, 176));
    sceneryBox(target, x + 36, y - 18, 8, 6, sf::Color(236, 128, 176));
}

// ch1 the false garden â€” looks peaceful on purpose
void drawLandMeadow(sf::RenderTarget& target, float time) {
    drawCodedexSkyBand(target, sf::Color(70, 188, 236), sf::Color(186, 236, 252));
    sceneryBox(target, 720, 70, 56, 56, sf::Color(255, 236, 140));
    sceneryBox(target, 736, 54, 24, 16, sf::Color(255, 236, 140));
    const float driftA = fmod(time * 22.f, 1100.f) - 90.f;
    const float driftB = fmod(time * 14.f + 400.f, 1100.f) - 90.f;
    drawPuffCloud(target, driftA, 70.f + sin(time) * 4.f, sf::Color::White);
    drawPuffCloud(target, driftA + 260.f, 96.f, sf::Color(230, 246, 255));
    drawPuffCloud(target, driftB, 54.f, sf::Color::White);
    drawPuffCloud(target, driftB + 310.f, 110.f, sf::Color(214, 240, 252));
    // far teal range, then nearer forested hills
    for (int i = 0; i < 5; ++i) {
        const float x = i * 210.f - 40.f;
        sceneryBox(target, x, 250, 160, 80, sf::Color(46, 120, 118));
        sceneryBox(target, x + 40, 210, 90, 50, sf::Color(38, 104, 108));
    }
    for (int i = 0; i < 6; ++i) {
        const float x = i * 180.f - 20.f;
        sceneryBox(target, x, 290, 200, 90, sf::Color(36, 92, 70));
        sceneryBox(target, x + 50, 250, 90, 50, sf::Color(28, 78, 62));
    }
    sceneryBox(target, 0, 340, 960, 140, sf::Color(86, 186, 86));
    sceneryBox(target, 0, 392, 960, 88, sf::Color(58, 148, 72));
    const int pineX[8] = {40, 110, 210, 330, 520, 610, 740, 880};
    for (int i = 0; i < 8; ++i)
        drawPine(target, static_cast<float>(pineX[i]), 268.f + (i % 3) * 8.f,
                 sf::Color(18, 78, 48), sf::Color(28, 110, 62), sf::Color(54, 150, 78));
    for (int i = 0; i < 28; ++i) {
        const float sway = sin(time * 2.4f + i * 0.6f) * 3.f;
        drawFlower(target, 24.f + i * 34.f, 400.f + (i % 4) * 10.f, sway,
                   i % 3 == 0 ? sf::Color(236, 118, 168) : sf::Color(255, 150, 186));
    }
    const bool flap = sin(time * 8.f) > 0.f;
    drawBird(target, fmod(time * 70.f, 980.f), 120.f + sin(time * 2.f) * 8.f, flap);
    drawBird(target, fmod(time * 55.f + 300.f, 980.f), 150.f, !flap);
    drawCrtBuddy(target, 70.f, 368.f + sin(time * 2.2f) * 2.f);
}

// ch2 the foundry â€” furnaces and catwalk silhouettes
void drawLandFoundry(sf::RenderTarget& target, float time) {
    drawCodedexSkyBand(target, sf::Color(28, 16, 18), sf::Color(90, 42, 28));
    sceneryBox(target, 0, 280, 960, 200, sf::Color(42, 28, 28));
    for (int i = 0; i < 6; ++i) {
        const float x = 40.f + i * 160.f;
        sceneryBox(target, x, 180, 70, 300, sf::Color(56, 32, 28));
        sceneryBox(target, x + 10, 200, 50, 70, sf::Color(255, 90 + static_cast<int>(sin(time * 5.f + i) * 40.f), 40));
        sceneryBox(target, x + 22, 140, 26, 40, sf::Color(70, 70, 80));
        for (int s = 0; s < 5; ++s)
            sceneryBox(target, x + 18.f + sin(time * 3.f + i) * 4.f, 120.f - s * 16.f - fmod(time * 20.f, 16.f),
                       18, 10, sf::Color(80, 80, 90, 140));
    }
    for (int i = 0; i < 4; ++i) {
        sceneryBox(target, 80.f + i * 220.f, 250, 140, 8, sf::Color(90, 70, 60));
        sceneryBox(target, 80.f + i * 220.f, 320, 140, 8, sf::Color(90, 70, 60));
    }
    sceneryBox(target, 0, 400, 960, 80, sf::Color(32, 22, 22));
}

// ch3 corrupted servers â€” racks, glitch, floating braces
void drawLandServers(sf::RenderTarget& target, float time) {
    sceneryBox(target, 0, 0, 960, 540, sf::Color(10, 12, 28));
    for (int y = 0; y < 54; ++y) {
        if (y % 4 != 0) continue;
        sceneryBox(target, 0, static_cast<float>(y * 10), 960, 2, sf::Color(40, 24, 80, 80));
    }
    for (int r = 0; r < 8; ++r) {
        const float x = 30.f + r * 118.f;
        sceneryBox(target, x, 120, 70, 320, sf::Color(24, 28, 48));
        for (int row = 0; row < 12; ++row) {
            const bool blink = static_cast<int>(time * 6.f + r + row) % 3 != 0;
            sceneryBox(target, x + 8, 132.f + row * 24, 54, 10, sf::Color(16, 18, 32));
            sceneryBox(target, x + 12, 134.f + row * 24, 8, 6,
                       blink ? sf::Color(80, 255, 160) : sf::Color(40, 80, 60));
            sceneryBox(target, x + 28, 134.f + row * 24, 8, 6,
                       blink && row % 2 == 0 ? sf::Color(255, 90, 130) : sf::Color(80, 40, 50));
        }
    }
    for (int i = 0; i < 10; ++i) {
        const float x = fmod(20.f + i * 90.f + time * 40.f, 1000.f) - 40.f;
        const float y = 40.f + (i * 29) % 160 + sin(time + i) * 8.f;
        sceneryBox(target, x, y, 8, 28, sf::Color(164, 120, 255));
        sceneryBox(target, x + 32, y, 8, 28, sf::Color(164, 120, 255));
    }
    const int slash = static_cast<int>(time * 10.f) % 40;
    sceneryBox(target, 0, static_cast<float>(slash * 12), 960, 6, sf::Color(255, 70, 210, 90));
    sceneryBox(target, 0, 430, 960, 50, sf::Color(16, 18, 36));
}

// ch4 automation plant â€” arms, belts, ghost-door factory
void drawLandPlant(sf::RenderTarget& target, float time) {
    drawCodedexSkyBand(target, sf::Color(18, 40, 48), sf::Color(70, 110, 108));
    sceneryBox(target, 0, 300, 960, 180, sf::Color(36, 52, 56));
    for (int i = 0; i < 5; ++i) {
        const float x = 60.f + i * 180.f;
        const float swing = sin(time * 2.f + i) * 18.f;
        sceneryBox(target, x, 160, 16, 160, sf::Color(70, 90, 96));
        sceneryBox(target, x + 16, 200 + swing, 70, 14, sf::Color(120, 160, 150));
        sceneryBox(target, x + 70, 196 + swing, 18, 22, sf::Color(200, 230, 210));
    }
    const float belt = fmod(time * 80.f, 48.f);
    for (int i = 0; i < 22; ++i) sceneryBox(target, i * 48.f - belt, 410, 36, 10, sf::Color(90, 110, 108));
    sceneryBox(target, 0, 430, 960, 50, sf::Color(28, 40, 44));
}

// ch5 broken desktop â€” wallpaper, taskbar, windows
void drawLandDesktop(sf::RenderTarget& target, float time) {
    sceneryBox(target, 0, 0, 960, 540, sf::Color(8, 70, 140));
    sceneryBox(target, 0, 0, 960, 28, sf::Color(20, 40, 70));
    for (int i = 0; i < 8; ++i) {
        const float x = 40.f + i * 110.f;
        sceneryBox(target, x, 48, 36, 36, sf::Color(240, 220, 80));
        sceneryBox(target, x + 8, 88, 20, 8, sf::Color(230, 230, 240));
    }
    const float bob = sin(time * 1.6f) * 6.f;
    sceneryBox(target, 180, 140 + bob, 240, 160, sf::Color(200, 210, 220));
    sceneryBox(target, 180, 140 + bob, 240, 22, sf::Color(40, 80, 160));
    sceneryBox(target, 400, 140 + bob, 18, 18, sf::Color(220, 70, 70));
    sceneryBox(target, 520, 200 - bob, 280, 150, sf::Color(210, 216, 224));
    sceneryBox(target, 520, 200 - bob, 280, 22, sf::Color(50, 90, 170));
    sceneryBox(target, 0, 500, 960, 40, sf::Color(24, 48, 80));
    sceneryBox(target, 8, 508, 40, 24, sf::Color(40, 90, 160));
}

// ch6 system core â€” reactor rings and pulse
void drawLandCore(sf::RenderTarget& target, float time) {
    sceneryBox(target, 0, 0, 960, 540, sf::Color(8, 6, 18));
    const float pulse = 0.5f + 0.5f * sin(time * 4.f);
    for (int r = 5; r >= 1; --r) {
        const float s = r * 36.f + pulse * 8.f;
        sceneryBox(target, 480 - s, 220 - s * 0.4f, s * 2, 16, sf::Color(40, 80, static_cast<sf::Uint8>(160 + pulse * 80)));
        sceneryBox(target, 480 - s, 220 + s * 0.4f, s * 2, 16, sf::Color(40, 80, static_cast<sf::Uint8>(160 + pulse * 80)));
    }
    sceneryBox(target, 448, 188, 64, 64, sf::Color(static_cast<sf::Uint8>(80 + pulse * 120), 220, 255));
    for (int i = 0; i < 12; ++i) {
        sceneryBox(target, 40.f + i * 80.f, 80.f + sin(time * 3.f + i) * 10.f, 10, 10,
                   sf::Color(120, 255, static_cast<sf::Uint8>(180 + pulse * 40)));
    }
    sceneryBox(target, 0, 400, 960, 80, sf::Color(16, 12, 28));
    for (int i = 0; i < 16; ++i)
        sceneryBox(target, i * 60.f, 430 + sin(time * 6.f + i) * 4.f, 40, 8, sf::Color(70, 180, 255, 160));
}

void drawChapterBackdrop(sf::RenderTarget& target, int chapter, float time) {
    if (chapter == 1) drawLandMeadow(target, time);
    else if (chapter == 2) drawLandFoundry(target, time);
    else if (chapter == 3) drawLandServers(target, time);
    else if (chapter == 4) drawLandPlant(target, time);
    else if (chapter == 5) drawLandDesktop(target, time);
    else if (chapter == 6) drawLandCore(target, time);
    else drawLandMeadow(target, time);
    // shared playfield fringe under the ground collider
    sceneryBox(target, 0, 452, 960, 8, sf::Color(40, 48, 56, 200));
}
}

Level::Level() : Level("test chunk") {}
Level::Level(const string& name) : name_(name), trapCount_(0), baseGravity_(900.f), pitLeft_(0.f), pitRight_(0.f) {
    ground_.setSize(sf::Vector2f(960.f, 40.f));
    ground_.setPosition(0.f, 480.f);
    ground_.setFillColor(sf::Color(60, 60, 70));
    pit_.setFillColor(sf::Color(12, 10, 16));
    pit_.setSize(sf::Vector2f(0.f, 40.f));
    pit_.setPosition(0.f, 480.f);
    for (int i = 0; i < MAX_TRAPS; ++i) {
        traps_[i] = 0;
    }
}

Level::~Level() {
    clearWorld();
    for (int i = 0; i < trapCount_; ++i) {
        delete traps_[i];
        traps_[i] = 0;
    }
    trapCount_ = 0;
}

void Level::addTrap(Trap* trap) {
    if (!trap) return;
    if (trapCount_ >= MAX_TRAPS) { delete trap; return; }
    trap->setAssets(assets_);
    traps_[trapCount_] = trap;
    ++trapCount_;
}

void Level::clearTraps() {
    clearWorld();
    for (int i = 0; i < trapCount_; ++i) {
        delete traps_[i];
        traps_[i] = 0;
    }
    trapCount_ = 0;
}

void Level::setName(const string& name) { name_ = name; }

void Level::setPit(float left, float right) {
    pitLeft_ = left;
    pitRight_ = right;
    if (right <= left) {
        pit_.setSize(sf::Vector2f(0.f, 40.f));
        return;
    }
    // same visible depth as ground, otherwise a black strip gives the hidden lid away
    pit_.setSize(sf::Vector2f(right - left, 40.f));
    pit_.setPosition(left, 480.f);
}

void Level::setBaseGravity(float g) { baseGravity_ = g; }
float Level::getBaseGravity() const { return baseGravity_; }

void Level::update(float dt, Player& player, DeveloperDirector& dev, PatchManager& patches) {
    sceneTime_ += dt;
    if (sceneTime_ > 500.f) sceneTime_ -= 500.f;
    hitByTrap_ = false;
    patches.update(dt, player, *this);
    if (plate_) {
        plate_->setPressed(plate_->touches(player) || (ghostOn_ && plate_->touches(ghostBounds_)));
        plate_->update(dt);
    }
    if (door_) door_->update(dt);
    const sf::FloatRect oldBounds = player.getBounds();
    for (int i = 0; i < platformCount_; ++i) {
        const sf::FloatRect before = platforms_[i]->getBounds();
        const bool riding = player.isOnGround() && oldBounds.left + oldBounds.width > before.left
            && oldBounds.left < before.left + before.width
            && oldBounds.top + oldBounds.height >= before.top - 1.f
            && oldBounds.top + oldBounds.height <= before.top + 1.f;
        platforms_[i]->update(dt);
        if (riding) player.setPosition(player.getPosition() + platforms_[i]->getLastMove());
    }

    for (int i = 0; i < trapCount_; ++i) {
        if (traps_[i]) traps_[i]->update(dt);
    }

    if (!player.isAlive()) return;

    for (int i = 0; i < trapCount_; ++i) {
        if (traps_[i] && traps_[i]->isActive()) traps_[i]->watchPlayer(player, dt);
    }

    // move first so traps check where the player is now
    player.applyGravity(baseGravity_, dt);
    player.update(dt);
    if (door_ && door_->isSolid()) pushOut(player, oldBounds, door_->getBounds());
    for (int i = 0; i < platformCount_; ++i) {
        if (!platforms_[i]->isSolid()) continue;
        if (platforms_[i]->isJumpThrough())
            landOnSurface(player, oldBounds, platforms_[i]->getBounds());
        else
            pushOut(player, oldBounds, platforms_[i]->getBounds());
    }
    // the dragged popup stays one way so you can jump up onto it from below
    if (popupOn_) landOnSurface(player, oldBounds, popupBounds_);
    keepOnGround(player);
    keepOnScreen(player);

    if (!player.isAlive()) {
        dev.onPlayerDeath(player, 0);
        dev.maybeDropPatch(player, *this, patches);
        patches.applyQueued(player, *this);
        return;
    }

    checkTraps(player, dev, patches);
    if (!player.isAlive()) return;
    if (chapter_ == 6) {
        if (boss_.isDefeated()) {
            // hussain: dev is gone, the floor splits open from the middle and you fall out of the game
            floorOpen_ += 700.f * dt;
            if (floorOpen_ > 480.f) floorOpen_ = 480.f;
            setPit(480.f - floorOpen_, 480.f + floorOpen_);
            // fall all the way off the bottom before the results page shows up
            player.setFallDeath(false);
            if (player.getPosition().getY() > 600.f) event_ = LevelEvent::BossWin;
            return;
        }
        boss_.update(dt, player, shieldOn_, shield_);
        if (!player.isAlive()) {
            dev.onPlayerDeath(player, 0);
            dev.maybeDropPatch(player, *this, patches);
            return;
        }
        // hussain: once the build glitches out only the floor is left
        if (boss_.getPhase() != BossPhase::Beams && boss_.getPhase() != BossPhase::Glitch) {
            for (int i = 0; i < platformCount_; ++i) platforms_[i]->setEnabled(false);
        }
        return;
    }
    if (betrayed_) {
        betrayalTimer_ += dt;
        if (!betrayalNudged_ && betrayalTimer_ >= kBetrayalWarn) betrayalNudged_ = true;
    }
    if (glitchTimer_ > 0.f) glitchTimer_ -= dt;
    if (checkpoint_) checkpoint_->update(dt);
    for (int i = 0; i < 2; ++i) if (exits_[i]) exits_[i]->update(dt);
    checkWorld(player, dev, patches);
}

void Level::draw(sf::RenderTarget& target) const {
    const bool blackedOut = chapter_ == 6 && boss_.getPhase() != BossPhase::Beams
        && boss_.getPhase() != BossPhase::Glitch;
    if (blackedOut) sceneryBox(target, 0, 0, 960, 540, sf::Color::Black);
    else drawBackground(target);
    target.draw(ground_);
    if (pitRight_ > pitLeft_) target.draw(pit_);
    if (chapter_ == 1 && betrayed_ && betrayalTimer_ >= kBetrayalWarn) {
        sf::RectangleShape hole(sf::Vector2f(60.f, 56.f));
        hole.setPosition(810.f, 480.f);
        hole.setFillColor(sf::Color(12, 10, 16));
        target.draw(hole);
    }
    if (checkpoint_) checkpoint_->draw(target);
    for (int i = 0; i < platformCount_; ++i) platforms_[i]->draw(target);
    if (plate_) plate_->draw(target);
    if (door_) door_->draw(target);
    if (chapter_ == 6) boss_.draw(target);
    for (int i = 0; i < 2; ++i) if (exits_[i]) exits_[i]->draw(target);
    for (int i = 0; i < trapCount_; ++i) {
        if (traps_[i]) traps_[i]->draw(target);
    }
    // arsalan: tiny glitch bars, no random collision changes hidden in drawing
    if (glitchTimer_ > 0.f) {
        for (int i = 0; i < 4; ++i) {
            sf::RectangleShape line(sf::Vector2f(150.f, 3.f));
            line.setPosition(70.f + i * 210.f, 275.f + i * 28.f + glitchTimer_ * 8.f);
            line.setFillColor(sf::Color(220, 70, 200, 120));
            target.draw(line);
        }
    }
}

void Level::drawBackground(sf::RenderTarget& target) const {
    const int chapter = chapter_ >= 1 && chapter_ <= 6 ? chapter_ : 1;
    drawChapterBackdrop(target, chapter, sceneTime_);
}

void Level::checkTraps(Player& player, DeveloperDirector& dev, PatchManager& patches) {
    for (int i = 0; i < trapCount_; ++i) {
        Trap* trap = traps_[i];
        if (!trap || !trap->isActive()) continue;

        const sf::FloatRect pb = player.getBounds();
        const sf::FloatRect tb = trap->getBounds();

        if (!pb.intersects(tb)) continue;

        trap->onPlayerTouch(player);

        if (trap->hurtsPlayer(player)) {
            player.kill();
            hitByTrap_ = true;
            lastHit_ = trap->getKind();
            dev.onPlayerDeath(player, trap);
            dev.maybeDropPatch(player, *this, patches);
            patches.applyQueued(player, *this);
            return;
        }
    }
}

void Level::keepOnGround(Player& player) {
    if (!player.isAlive()) return;
    if (player.isOnGround()) return; // an elevated platform already caught this frame

    const sf::FloatRect pb = player.getBounds();
    const sf::FloatRect gb = ground_.getGlobalBounds();

    // stand on fake floors until they dump you
    for (int i = 0; i < trapCount_; ++i) {
        if (!traps_[i] || !traps_[i]->holdsPlayer()) continue;
        const sf::FloatRect tb = traps_[i]->getBounds();
        const bool over =
            pb.left + pb.width > tb.left && pb.left < tb.left + tb.width;
        if (!over) continue;
        if (pb.top + pb.height < tb.top - 4.f) continue;
        if (pb.top + pb.height > tb.top + 16.f) continue;
        player.landOn(tb.top + kStandSink);
        return;
    }

    // pit in the floor, fake platforms are supposed to cover this
    const float feetX = pb.left + pb.width * 0.5f;
    if (chapter_ == 1 && betrayed_ && betrayalTimer_ >= kBetrayalWarn && feetX > 810.f && feetX < 870.f) return;
    if (pitRight_ > pitLeft_ && feetX > pitLeft_ && feetX < pitRight_) return;

    // off the end of the ground means you fall and die
    if (pb.left + pb.width <= gb.left || pb.left >= gb.left + gb.width) return;
    if (pb.top + pb.height < gb.top) return;
    // already sunk past the edge, dont pop back up through the side
    if (pb.top + pb.height > gb.top + pb.height) return;

    player.landOn(gb.top);
}

void Level::resetTraps() {
    boss_.reset();
    if (chapter_ == 6 && floorOpen_ > 0.f) setPit(0.f, 0.f);
    floorOpen_ = 0.f;
    ghostOn_ = false;
    popupOn_ = false;
    hitByTrap_ = false;
    if (plate_) plate_->reset();
    if (door_) door_->reset();
    for (int i = 0; i < platformCount_; ++i) {
        platforms_[i]->reset();
        // the final fight switches ledges off, a restart brings them back
        if (chapter_ == 6) platforms_[i]->setEnabled(true);
    }
    for (int i = 0; i < trapCount_; ++i) {
        if (traps_[i]) traps_[i]->reset();
    }
    betrayed_ = false;
    betrayalTimer_ = 0.f;
    betrayalNudged_ = false;
    glitchTimer_ = 0.f;
    event_ = LevelEvent::None;
    if (finishSpike_) finishSpike_->setActive(false);
    for (int i = 0; i < 2; ++i) if (exits_[i]) exits_[i]->reset();
    if (exits_[1]) exits_[1]->setEnabled(false);
    // real checkpoint stays reached; fake one gets to lie again next attempt
    if (checkpoint_ && checkpoint_->isFake()) checkpoint_->reset();
}

void Level::clearWorld() {
    delete door_;
    door_ = 0;
    delete plate_;
    plate_ = 0;
    for (int i = 0; i < platformCount_; ++i) { delete platforms_[i]; platforms_[i] = 0; }
    platformCount_ = 0;
    ghostOn_ = false;
    popupOn_ = false;
    hitByTrap_ = false;
    shieldOn_ = false;
    floorOpen_ = 0.f;
    boss_.reset();
    delete checkpoint_;
    checkpoint_ = 0;
    for (int i = 0; i < 2; ++i) { delete exits_[i]; exits_[i] = 0; }
    finishSpike_ = 0;
    event_ = LevelEvent::None;
    betrayed_ = false;
    betrayalTimer_ = 0.f;
    betrayalNudged_ = false;
    glitchTimer_ = 0.f;
}

void Level::setupTrolls(int chapter) {
    clearWorld();
    chapter_ = chapter;
    sceneTime_ = 0.f;
    if (chapter == 6) { setAssets(assets_); return; }
    if (chapter == 4) {
        plate_ = new PressureSwitch(Position(220, 472), 70);
        door_ = new Door(Position(650, 170), 28, 310, plate_);
        door_->setColor(sf::Color(54, 111, 109));
        addPlatform(new MovingPlatform(Position(360, 412), 80, 16, Position(50, 0), 45));
    }
    const float flagX = chapter == 1 ? 560.f : (chapter == 2 ? 590.f : 640.f);
    if (chapter <= 3) checkpoint_ = new Checkpoint(Position(flagX, 424.f), chapter == 2);
    exits_[0] = new Exit(Position(805.f, 416.f), 48.f, 64.f, true);
    exits_[1] = new Exit(Position(905.f, 416.f), 48.f, 64.f, false);
    exits_[1]->setEnabled(false);
    if (chapter == 2 && trapCount_ < MAX_TRAPS) {
        finishSpike_ = TrapFactory::makeSpike(Position(850.f, 456.f), 0.f, 0.f);
        addTrap(finishSpike_);
        finishSpike_->setActive(false);
    }
    sf::Color dirt(60, 60, 70);
    if (chapter == 1) dirt = sf::Color(58, 148, 72);
    else if (chapter == 2) dirt = sf::Color(36, 28, 40);
    else if (chapter == 3) dirt = sf::Color(20, 12, 48);
    else if (chapter == 4) dirt = sf::Color(24, 52, 56);
    else if (chapter == 5) dirt = sf::Color(92, 54, 40);
    else if (chapter == 6) dirt = sf::Color(42, 16, 24);
    ground_.setFillColor(dirt);
    for (int i = 0; i < trapCount_; ++i) {
        if (traps_[i] && traps_[i]->getKind() == TrapKind::FakePlatform)
            traps_[i]->setFillColor(dirt);
    }
    setAssets(assets_);
}

void Level::setAssets(const AssetManager* assets) {
    assets_ = assets;
    for (int i = 0; i < trapCount_; ++i) if (traps_[i]) traps_[i]->setAssets(assets);
    if (checkpoint_) checkpoint_->setAssets(assets);
    for (int i = 0; i < 2; ++i) if (exits_[i]) exits_[i]->setAssets(assets);
}

void Level::checkWorld(Player& player, DeveloperDirector& dev, PatchManager& patches) {
    if (checkpoint_ && !checkpoint_->isReached() && checkpoint_->touches(player.getBounds())) {
        checkpoint_->markReached();
        if (checkpoint_->isFake()) {
            // fake progress never touches the real save or the actual spawn
            event_ = LevelEvent::FakeCheckpoint;
            dev.onFakeCheckpoint();
        } else {
            player.setSpawnPoint(Position(checkpoint_->getPosition().getX(), checkpoint_->getFloorY() - 36.f));
            event_ = LevelEvent::Checkpoint;
        }
    }
    if (exits_[0] && exits_[0]->isReachedBy(player)) {
        exits_[0]->use();
        betrayed_ = true;
        betrayalTimer_ = 0.f;
        event_ = LevelEvent::FakeExit;
        dev.onFakeExit(chapter_);
        if (chapter_ == 3) {
            glitchTimer_ = 3.f;
            patches.queuePatch(new ControlPatch());
            patches.applyQueued(player, *this);
        }
        return;
    }
    if (betrayed_ && betrayalTimer_ >= kBetrayalWarn) {
        if (exits_[1]) exits_[1]->setEnabled(true);
        if (finishSpike_) finishSpike_->setActive(true);
    }
    if (exits_[1] && exits_[1]->isReachedBy(player)) event_ = LevelEvent::RealExit;
}

void Level::setInteractionBounds(bool ghostOn, const sf::FloatRect& ghost, bool popupOn, const sf::FloatRect& popup) {
    ghostOn_ = ghostOn;
    ghostBounds_ = ghost;
    popupOn_ = popupOn;
    popupBounds_ = popup;
}

bool Level::wasLastHitBy(TrapKind kind) const {
    return hitByTrap_ && lastHit_ == kind;
}

void Level::setShield(bool on, const sf::FloatRect& shield) {
    shieldOn_ = on;
    shield_ = shield;
}

void Level::addPlatform(Platform* platform) {
    if (!platform) return;
    if (platformCount_ >= MAX_PLATFORMS) { delete platform; return; }
    platforms_[platformCount_++] = platform;
}

void Level::landOnSurface(Player& player, const sf::FloatRect& oldBounds, const sf::FloatRect& surface) {
    const sf::FloatRect box = player.getBounds();
    if (player.getVelocity().getY() < 0.f) return;
    if (box.left + box.width <= surface.left || box.left >= surface.left + surface.width) return;
    if (oldBounds.top + oldBounds.height > surface.top + 1.f) return;
    if (box.top + box.height < surface.top) return;
    player.landOn(surface.top);
}

void Level::pushOut(Player& player, const sf::FloatRect& oldBounds, const sf::FloatRect& block) {
    const sf::FloatRect box = player.getBounds();
    if (!box.intersects(block)) return;
    const float blockBottom = block.top + block.height;
    const float blockRight = block.left + block.width;

    // where you were last frame tells us which side you came in from
    if (oldBounds.top + oldBounds.height <= block.top + kSideSlack) {
        player.landOn(block.top);
        return;
    }
    if (oldBounds.top >= blockBottom - kSideSlack) {
        player.bumpHead(blockBottom);
        return;
    }
    if (oldBounds.left + oldBounds.width <= block.left + kSideSlack) {
        player.stopAt(block.left - box.width);
        return;
    }
    if (oldBounds.left >= blockRight - kSideSlack) {
        player.stopAt(blockRight);
        return;
    }

    // already inside (the door shut on you), take the shortest way out
    const float fromTop = box.top + box.height - block.top;
    const float fromBottom = blockBottom - box.top;
    const float fromLeft = box.left + box.width - block.left;
    const float fromRight = blockRight - box.left;
    float best = fromTop;
    if (fromBottom < best) best = fromBottom;
    if (fromLeft < best) best = fromLeft;
    if (fromRight < best) best = fromRight;

    if (best == fromTop) player.landOn(block.top);
    else if (best == fromBottom) player.bumpHead(blockBottom);
    else if (best == fromLeft) player.stopAt(block.left - box.width);
    else player.stopAt(blockRight);
}

void Level::keepOnScreen(Player& player) {
    if (!player.isAlive()) return;
    // no walking off the sides of the window
    const sf::FloatRect box = player.getBounds();
    if (box.left < 0.f) player.stopAt(0.f);
    else if (box.left + box.width > kScreenWidth) player.stopAt(kScreenWidth - box.width);
}

bool Level::isGhostDoorOpen() const { return door_ && door_->isOpen(); }
const DeveloperBoss& Level::getBoss() const { return boss_; }
bool Level::takeBossBlocked() { return boss_.takeBlocked(); }
bool Level::takeBossLockedOn() { return boss_.takeLockedOn(); }

LevelEvent Level::takeEvent() {
    const LevelEvent result = event_;
    event_ = LevelEvent::None;
    return result;
}

bool Level::hasBetrayed() const { return betrayed_; }

float Level::getBetrayalSecondsLeft() const {
    if (!betrayed_ || betrayalTimer_ >= kBetrayalWarn) return 0.f;
    return kBetrayalWarn - betrayalTimer_;
}

string Level::getBetrayalHint() const {
    if (chapter_ == 1) return "floor near the fake door is about to leave â€” jump to the real exit";
    if (chapter_ == 2) return "finish spikes are deploying â€” move left, then use the far right door";
    if (chapter_ == 3) return "wrong door. real exit opens on the right after the timer";
    if (chapter_ == 4) return "ghost bait complete. real exit is further right";
    if (chapter_ == 5) return "cookies accepted. drag bridge if you need it, then far exit";
    return "the real exit unlocks after this countdown";
}

void Level::nudgePlayerFromBetrayal(Player& player) {
    if (chapter_ > 3) return;
    const sf::FloatRect box = player.getBounds();
    const float cx = box.left + box.width * 0.5f;
    if (cx < 700.f) return;
    player.stopAt(640.f);
}

const string& Level::getName() const { return name_; }
