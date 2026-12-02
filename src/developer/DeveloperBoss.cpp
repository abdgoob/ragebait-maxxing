#include "developer/DeveloperBoss.h"
#include "stubs/Player.h"

#include <cmath>
#include <cstring>

namespace {
// beams
const float kBeamTime = 18.f;  // survive this long, then the build breaks
// hussain: the first 4 strikes follow you slowly so you can dodge them,
// after that it tracks you properly and only the taunt box saves you
const int kDodgeStrikes = 4;
const float kFire = 0.3f;
const float kLaneW = 76.f;
// beams come out under the dev's monitor, so the taunt box at its usual spot is out of the way
const float kBeamTop = 236.f;
// glitch and outro
const float kGlitchTime = 3.5f;
const float kOutroTime = 2.6f;
// the developer himself, short enough to jump on from the floor
const float kDevW = 64.f;
const float kDevH = 68.f;
const float kDevTop = 480.f - kDevH;
const float kDevMinX = 470.f;
const float kDevMaxX = 840.f;
const float kWalk = 70.f;
// his projectiles fly just off the floor like bullets, jump them
const float kShotY = 446.f;
const float kShotH = 18.f;
const float kShotSpeed = 250.f;
const int kTextCount = 10;
// kept short so a full jump always clears the whole bullet
const char* kShotLines[kTextCount] = {
    "delete you;", "segfault", "~Player()", "pure virtual", "friend Pain;",
    "nullptr->you", "new Problem()", "#include pain", "UB detected", "throw Skill;"
};

void bossBox(sf::RenderTarget& target, float x, float y, float w, float h, sf::Color color) {
    sf::RectangleShape shape(sf::Vector2f(w, h));
    shape.setPosition(x, y);
    shape.setFillColor(color);
    target.draw(shape);
}

float shotWidth(int textIndex) {
    return 14.f + std::strlen(kShotLines[textIndex]) * 7.3f;
}

// every strike gets a bit faster than the one before, strikes = how many already fired
float warnFor(int strikes) {
    if (strikes < kDodgeStrikes) return 1.4f - 0.1f * strikes;
    const float warn = 1.f - 0.05f * (strikes - kDodgeStrikes);
    return warn < 0.75f ? 0.75f : warn;
}

float lockFor(int strikes) {
    // dodge strikes stop moving early so you can step out of the lane
    return strikes < kDodgeStrikes ? 0.35f - 0.05f * strikes : 0.12f;
}

float followFor(int strikes) {
    // slower than your run speed while dodging, then basically glued to you
    return strikes < kDodgeStrikes ? 60.f + 35.f * strikes : 1800.f;
}

float restFor(int strikes) {
    const float rest = 0.45f - 0.03f * strikes;
    return rest < 0.25f ? 0.25f : rest;
}

void moveToward(float& x, float target, float speed, float dt) {
    const float diff = target - x;
    const float stepMax = speed * dt;
    if (std::fabs(diff) <= stepMax) x = target;
    else x += diff > 0.f ? stepMax : -stepMax;
}
}

DeveloperBoss::DeveloperBoss() { reset(); }

void DeveloperBoss::reset() {
    phase_ = BossPhase::Beams;
    phaseTime_ = 0.f;
    attackTime_ = 0.f;
    warningX_ = 442.f;
    blink_ = 0.f;
    strikes_ = 0;
    lockedFlag_ = false;
    fired_ = false;
    blockedY_ = -1.f;
    blocks_ = 0;
    blockedFlag_ = false;
    defeated_ = false;
    devX_ = 760.f;
    walkDir_ = -1.f;
    shotTimer_ = 0.8f;
    nextShot_ = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) {
        shotOn_[i] = false;
        shotX_[i] = 0.f;
        shotDir_[i] = -1.f;
        shotText_[i] = 0;
    }
}

void DeveloperBoss::update(float dt, Player& player) {
    update(dt, player, false, sf::FloatRect());
}

void DeveloperBoss::update(float dt, Player& player, bool shieldOn, const sf::FloatRect& shield) {
    if (defeated_ || dt <= 0.f) return;
    if (phase_ != BossPhase::Outro && !player.isAlive()) return;
    phaseTime_ += dt;
    if (phase_ == BossPhase::Beams) {
        updateBeams(dt, player, shieldOn, shield);
    } else if (phase_ == BossPhase::Glitch) {
        if (phaseTime_ >= kGlitchTime) {
            phase_ = BossPhase::Fight;
            phaseTime_ = 0.f;
        }
    } else if (phase_ == BossPhase::Fight) {
        updateFight(dt, player);
    } else if (phase_ == BossPhase::Outro) {
        if (phaseTime_ >= kOutroTime) {
            phase_ = BossPhase::Done;
            defeated_ = true;
        }
    }
}

void DeveloperBoss::updateBeams(float dt, Player& player, bool shieldOn, const sf::FloatRect& shield) {
    const sf::FloatRect pb = player.getBounds();
    const float target = pb.left + pb.width * 0.5f - kLaneW * 0.5f;
    const float warn = warnFor(strikes_);
    // only the first shot starts on you, after that it slides over from where it last struck
    if (strikes_ == 0 && attackTime_ == 0.f) warningX_ = target;
    attackTime_ += dt;
    // flicker speeds up as the shot gets closer
    float closeness = attackTime_ / warn;
    if (closeness > 1.f) closeness = 1.f;
    blink_ += dt * (3.f + 22.f * closeness);
    if (attackTime_ < warn - lockFor(strikes_)) moveToward(warningX_, target, followFor(strikes_), dt);

    if (attackTime_ >= warn && !fired_) {
        fired_ = true;
        const float mid = warningX_ + kLaneW * 0.5f;
        // the box has to be down in the beam and still above your head
        const float shieldBottom = shield.top + shield.height;
        const bool covered = shieldOn && mid >= shield.left && mid <= shield.left + shield.width
            && shieldBottom > kBeamTop + 8.f && shieldBottom <= pb.top + 4.f;
        if (covered) {
            // beam stops on the top edge of the box, sparks go there too
            blockedY_ = shield.top < kBeamTop ? kBeamTop : shield.top;
            ++blocks_;
            blockedFlag_ = true;
        } else {
            blockedY_ = -1.f;
        }
    }
    if (fired_ && attackTime_ < warn + kFire && blockedY_ < 0.f
        && pb.intersects(sf::FloatRect(warningX_, kBeamTop, kLaneW, 480.f - kBeamTop))) {
        player.kill();
        return;
    }
    if (attackTime_ >= warn + kFire + restFor(strikes_)) {
        attackTime_ = 0.f;
        fired_ = false;
        blink_ = 0.f;
        blockedY_ = -1.f;
        ++strikes_;
        if (strikes_ == kDodgeStrikes) lockedFlag_ = true;
        if (phaseTime_ >= kBeamTime) {
            phase_ = BossPhase::Glitch;
            phaseTime_ = 0.f;
        }
    }
}

void DeveloperBoss::fireShot() {
    for (int i = 0; i < MAX_SHOTS; ++i) {
        if (shotOn_[i]) continue;
        shotOn_[i] = true;
        shotText_[i] = nextShot_ % kTextCount;
        ++nextShot_;
        // thrown out of whichever side faces the player
        shotDir_[i] = walkDir_;
        shotX_[i] = walkDir_ < 0.f ? devX_ - shotWidth(shotText_[i]) : devX_ + kDevW;
        return;
    }
}

void DeveloperBoss::updateFight(float dt, Player& player) {
    const sf::FloatRect pb = player.getBounds();
    const float playerMid = pb.left + pb.width * 0.5f;
    // always faces you and shuffles toward you
    walkDir_ = playerMid < devX_ + kDevW * 0.5f ? -1.f : 1.f;
    devX_ += walkDir_ * kWalk * dt;
    if (devX_ < kDevMinX) devX_ = kDevMinX;
    if (devX_ > kDevMaxX) devX_ = kDevMaxX;

    shotTimer_ -= dt;
    if (shotTimer_ <= 0.f) {
        fireShot();
        // throws a bit faster the longer the fight goes
        float gap = 1.45f - phaseTime_ * 0.02f;
        if (gap < 1.05f) gap = 1.05f;
        shotTimer_ = gap;
    }
    for (int i = 0; i < MAX_SHOTS; ++i) {
        if (!shotOn_[i]) continue;
        shotX_[i] += shotDir_[i] * kShotSpeed * dt;
        if (shotX_[i] > 1000.f || shotX_[i] + shotWidth(shotText_[i]) < -40.f) shotOn_[i] = false;
    }

    // stomp: falling, and last frame your feet were still above his head
    const float vy = player.getVelocity().getY();
    const float feet = pb.top + pb.height;
    const bool overHim = pb.left + pb.width > devX_ + 4.f && pb.left < devX_ + kDevW - 4.f;
    if (vy > 0.f && overHim && feet >= kDevTop && feet - vy * dt <= kDevTop + 10.f) {
        player.landOn(kDevTop);
        phase_ = BossPhase::Outro;
        phaseTime_ = 0.f;
        for (int i = 0; i < MAX_SHOTS; ++i) shotOn_[i] = false;
        return;
    }
    if (pb.intersects(getDevBounds())) {
        player.kill();
        return;
    }
    const sf::FloatRect core(pb.left + 3.f, pb.top + 3.f, pb.width - 6.f, pb.height - 6.f);
    for (int i = 0; i < MAX_SHOTS; ++i) {
        if (shotOn_[i] && core.intersects(getShotBounds(i))) {
            player.kill();
            return;
        }
    }
}

BossPhase DeveloperBoss::getPhase() const { return phase_; }
bool DeveloperBoss::isDefeated() const { return defeated_; }

float DeveloperBoss::getPhaseProgress() const {
    float total = 1.f;
    if (phase_ == BossPhase::Beams) total = kBeamTime;
    else if (phase_ == BossPhase::Glitch) total = kGlitchTime;
    else if (phase_ == BossPhase::Outro) total = kOutroTime;
    else return phase_ == BossPhase::Done ? 1.f : 0.f;
    const float p = phaseTime_ / total;
    return p > 1.f ? 1.f : p;
}

float DeveloperBoss::getWarningX() const { return warningX_; }
bool DeveloperBoss::isFiring() const {
    return phase_ == BossPhase::Beams && fired_ && attackTime_ < warnFor(strikes_) + kFire;
}
int DeveloperBoss::getBlocks() const { return blocks_; }
int DeveloperBoss::getStrikes() const { return strikes_; }

bool DeveloperBoss::takeLockedOn() {
    const bool result = lockedFlag_;
    lockedFlag_ = false;
    return result;
}

bool DeveloperBoss::takeBlocked() {
    const bool result = blockedFlag_;
    blockedFlag_ = false;
    return result;
}

bool DeveloperBoss::isShotActive(int i) const { return i >= 0 && i < MAX_SHOTS && shotOn_[i]; }

sf::FloatRect DeveloperBoss::getShotBounds(int i) const {
    if (i < 0 || i >= MAX_SHOTS) return sf::FloatRect();
    return sf::FloatRect(shotX_[i], kShotY, shotWidth(shotText_[i]), kShotH);
}

const char* DeveloperBoss::getShotText(int i) const {
    if (i < 0 || i >= MAX_SHOTS) return "";
    return kShotLines[shotText_[i]];
}

sf::FloatRect DeveloperBoss::getDevBounds() const {
    // body only, the top strip is his head and that is where you stomp
    return sf::FloatRect(devX_ + 4.f, kDevTop + 10.f, kDevW - 8.f, kDevH - 10.f);
}

void DeveloperBoss::drawBeams(sf::RenderTarget& target) const {
    // the dev's monitor hanging over the arena, same look as before
    const sf::Color face(244, 124, 144);
    bossBox(target, 390, 120, 180, 90, sf::Color(66, 77, 105));
    bossBox(target, 399, 129, 162, 72, sf::Color(11, 20, 36));
    const bool angry = blocks_ >= 4;
    bossBox(target, 431, 150, 20, angry ? 5.f : 8.f, face);
    bossBox(target, 509, 150, 20, angry ? 5.f : 8.f, face);
    bossBox(target, 457, 180, 46, 5, face);
    bossBox(target, 468, 210, 24, 14, sf::Color(66, 77, 105));
    // survive bar
    bossBox(target, 390, 228, 180, 5, sf::Color(20, 30, 46));
    bossBox(target, 390, 228, 180.f * getPhaseProgress(), 5, face);

    const float laneH = 480.f - kBeamTop;
    if (fired_ && attackTime_ < warnFor(strikes_) + kFire) {
        const float bottom = blockedY_ >= 0.f ? blockedY_ : 480.f;
        bossBox(target, warningX_ - 6.f, kBeamTop, kLaneW + 12.f, bottom - kBeamTop, sf::Color(255, 60, 100, 90));
        bossBox(target, warningX_, kBeamTop, kLaneW, bottom - kBeamTop, sf::Color(255, 100, 125, 230));
        bossBox(target, warningX_ + kLaneW * 0.35f, kBeamTop, kLaneW * 0.3f, bottom - kBeamTop,
                sf::Color(255, 235, 240));
        if (blockedY_ >= 0.f) {
            // sparks where it hits the box
            for (int i = 0; i < 8; ++i) {
                const float sx = warningX_ - 10.f + i * 12.f;
                const float sy = blockedY_ - 6.f - static_cast<float>((i * 37 + static_cast<int>(attackTime_ * 90.f)) % 18);
                bossBox(target, sx, sy, 5, 5, sf::Color(255, 230, 120));
            }
        }
        return;
    }
    // warning lane blinks, faster as the shot comes. orange while dodgeable, red once it tracks you
    const bool on = std::fmod(blink_, 1.f) < 0.5f;
    const sf::Color tint = strikes_ < kDodgeStrikes ? sf::Color(255, 170, 100) : sf::Color(255, 90, 110);
    bossBox(target, warningX_, kBeamTop, kLaneW, laneH, sf::Color(tint.r, tint.g, tint.b, on ? 70 : 15));
    bossBox(target, warningX_, kBeamTop, 2, laneH, sf::Color(tint.r, tint.g, tint.b, on ? 200 : 60));
    bossBox(target, warningX_ + kLaneW - 2.f, kBeamTop, 2, laneH, sf::Color(tint.r, tint.g, tint.b, on ? 200 : 60));
    bossBox(target, warningX_, 477, kLaneW, 3, tint);
}

void DeveloperBoss::drawDev(sf::RenderTarget& target, float breakup) const {
    // drawn as a grid of chunks so he can fall apart at the end
    const sf::Color hoodie(92, 70, 120);
    const sf::Color screen(11, 20, 36);
    const sf::Color frame(66, 77, 105);
    const sf::Color eye(244, 124, 144);
    const int cols = 8;
    const int rows = 9;
    const float cw = kDevW / cols;
    const float ch = kDevH / rows;
    const sf::Uint8 alpha = static_cast<sf::Uint8>(255.f * (1.f - breakup));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            sf::Color color = hoodie;
            if (r < 4) {
                // monitor head
                color = (r == 0 || c == 0 || c == cols - 1 || r == 3) ? frame : screen;
                const bool leftEye = walkDir_ < 0.f ? c == 2 : c == 3;
                const bool rightEye = walkDir_ < 0.f ? c == 4 : c == 5;
                if (r == 1 && (leftEye || rightEye)) color = eye;
                if (r == 2 && c >= 2 && c <= 5) color = sf::Color(200, 90, 110);
            } else if (r >= 7) {
                // legs with a gap
                if (c == 3 || c == 4) continue;
                color = sf::Color(40, 44, 60);
            } else if (c == 0 || c == cols - 1) {
                color = sf::Color(70, 54, 96);
            }
            color.a = alpha;
            const int seed = r * 31 + c * 17;
            const float dx = breakup * ((seed % 13) - 6) * 9.f;
            const float dy = breakup * breakup * (40.f + (seed % 7) * 30.f) - breakup * ((seed % 5) * 14.f);
            bossBox(target, devX_ + c * cw + dx, kDevTop + r * ch + dy, cw - 1.f, ch - 1.f, color);
        }
    }
}

void DeveloperBoss::draw(sf::RenderTarget& target) const {
    if (phase_ == BossPhase::Beams) {
        drawBeams(target);
        return;
    }
    if (phase_ == BossPhase::Glitch) {
        // monitor shakes while the build falls apart, the game draws the black on top
        const float shake = std::sin(phaseTime_ * 70.f) * 6.f;
        bossBox(target, 390 + shake, 120, 180, 90, sf::Color(66, 77, 105));
        bossBox(target, 399 + shake, 129, 162, 72, sf::Color(40, 10, 30));
        return;
    }
    if (phase_ == BossPhase::Fight) {
        drawDev(target, 0.f);
        for (int i = 0; i < MAX_SHOTS; ++i) {
            if (!shotOn_[i]) continue;
            const sf::FloatRect b = getShotBounds(i);
            bossBox(target, b.left, b.top, b.width, b.height, sf::Color(255, 70, 110));
            bossBox(target, b.left + 2.f, b.top + 2.f, b.width - 4.f, b.height - 4.f, sf::Color(40, 8, 20));
        }
        return;
    }
    if (phase_ == BossPhase::Outro) drawDev(target, getPhaseProgress());
}
