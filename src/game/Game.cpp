#include "game/Game.h"
#include "levels/LevelBuilder.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>

using namespace std;

Game::Game() : Game("assets/", "ragebait_save.txt") {}

Game::Game(const string& assetFolder) : Game(assetFolder, "ragebait_save.txt") {}

Game::Game(const string& assetFolder, const string& savePath)
    : assets_(assetFolder), player_(Position(80.f, 444.f)), level_("01 everything is fine"),
      state_(GameState::Menu), chapter_(1), ui_(assetFolder),
      popupSmall_(230.f, 190.f, 170.f, 80.f, true), savePath_(savePath), quit_(false),
      finalVictory_(false), ghostReplayEnabled_(false), interfacePopupEnabled_(false),
      shownPatch_(0), patchPopupTimer_(0.f), stateTimer_(0.f),
      sceneClock_(0.f), deathTimer_(0.f), menuDrop_(-1.f), workingPopup_(0), deathHint_(0),
      bossPhaseSeen_(BossPhase::Beams), menuPage_(MenuPage::Main) {
    srand(static_cast<unsigned int>(time(0)));
    progress_.load(savePath_);
    player_.setAssets(&assets_);
    level_.setAssets(&assets_);
    sounds_.setMuted(progress_.isMuted());
    loadChapter(1);
}

Game::~Game() { patches_.clearAll(player_, level_); }

void Game::loadChapter(int n) {
    if (n < 1) n = 1;
    if (n > 6) n = 6;
    chapter_ = n;
    patches_.clearAll(player_, level_);
    level_.setBaseGravity(900.f);
    LevelBuilder::fillChapter(level_, chapter_);
    player_.setGravityScale(1.f);
    player_.setControlsFlipped(false);
    player_.setSpawnPoint(Position(80.f, 444.f));
    player_.respawn();
    dev_ = DeveloperDirector();
    dev_.setPatchHappy(chapter_ == 3);
    dev_.onLevelStart(level_);
    summary_.startChapter();
    shownPatch_ = patches_.getAnnouncementCount();
    patchPopupTimer_ = 0.f;
    stateTimer_ = 0.f;
    attempts_.clear();
    ghostReplayEnabled_ = false;
    interfacePopupEnabled_ = false;
    ghost_.reset();
    setPopupsEnabled(false);
    if (chapter_ == 4) enableGhostReplay();
    if (chapter_ == 5) enableInterfacePopup();
    // only the final chapter lets you grab the taunt box
    taunt_.setDraggable(chapter_ == 6);
    bossPhaseSeen_ = BossPhase::Beams;
    deathTimer_ = 0.f;
    deathHint_ = 0;
    showMessage(dev_.getLastTaunt());
}

void Game::showMessage(const string& words) { showMessage(words, 5.f); }

void Game::showMessage(const string& words, float seconds) {
    taunt_.show(words, seconds);
    cout << words << "\n";
}

void Game::resumeAfterFakeVictory() {
    state_ = GameState::Playing;
    const Position spawn = player_.getSpawnPoint();
    const float safeX = spawn.getX() > 120.f ? spawn.getX() : 100.f;
    player_.respawn(Position(safeX, spawn.getY()));
    showMessage("fake win dismissed. " + level_.getBetrayalHint(), 6.5f);
}

void Game::respawnAfterDeath() {
    if (state_ != GameState::Dead) return;
    // same reset as a retry, but it isnt counted as one and the death taunt stays up
    patches_.applyQueued(player_, level_);
    level_.resetTraps();
    player_.respawn();
    if (ghostReplayEnabled_) {
        attempts_.startAttempt(player_.getPosition());
        ghost_.setVisible(attempts_.hasGhost());
        if (attempts_.hasGhost()) ghost_.setPosition(attempts_.getGhostPosition());
    }
    setPopupsEnabled(interfacePopupEnabled_);
    if (chapter_ == 6) {
        taunt_.setDraggable(true);
        bossPhaseSeen_ = BossPhase::Beams;
    }
    deathTimer_ = 0.f;
    state_ = GameState::Playing;
}

void Game::start() {
    if (state_ != GameState::Menu) return;
    int chapter = progress_.getHighestUnlocked();
    if (chapter > 6) chapter = 6;
    startChapter(chapter);
}

bool Game::startChapter(int chapter) {
    if (state_ != GameState::Menu) return false;
    if (chapter < 1 || chapter > 6 || !progress_.isUnlocked(chapter)) return false;
    patches_.clearAll(player_, level_);
    // a new run really is fresh, retries still keep the deaths
    player_ = Player(Position(80.f, 444.f));
    summary_.reset();
    finalVictory_ = false;
    loadChapter(chapter);
    beginIntro();
    sounds_.play(SoundCue::Click);
    return true;
}

void Game::beginIntro() {
    state_ = GameState::ChapterIntro;
    stateTimer_ = 0.f;
}

void Game::skipIntro() {
    if (state_ != GameState::ChapterIntro) return;
    state_ = GameState::Playing;
}

void Game::pause() {
    if (state_ != GameState::Playing) return;
    state_ = GameState::Paused;
    releasePopups();
    taunt_.release();
    sounds_.stopAll();
}

void Game::resume() {
    if (state_ != GameState::Paused) return;
    state_ = GameState::Playing;
    sounds_.play(SoundCue::Click);
}

void Game::retry() {
    if (state_ != GameState::Playing && state_ != GameState::Dead) return;
    // manual retry also counts as an attempt for the future ghost chapter
    if (ghostReplayEnabled_ && state_ == GameState::Playing) attempts_.finishAttempt();
    patches_.applyQueued(player_, level_);
    level_.resetTraps();
    dev_.onRetry(player_);
    if (ghostReplayEnabled_) {
        attempts_.startAttempt(player_.getPosition());
        ghost_.setVisible(attempts_.hasGhost());
        if (attempts_.hasGhost()) ghost_.setPosition(attempts_.getGhostPosition());
    }
    setPopupsEnabled(interfacePopupEnabled_);
    if (chapter_ == 6) {
        taunt_.setDraggable(true);
        bossPhaseSeen_ = BossPhase::Beams;
    }
    deathTimer_ = 0.f;
    state_ = GameState::Playing;
    progress_.addRetry();
    summary_.addRetry();
    saveProgress();
    showMessage(dev_.getLastTaunt());
    sounds_.play(SoundCue::Click);
}

void Game::returnToMenu() {
    if (state_ == GameState::Menu) return;
    state_ = GameState::Menu;
    menuPage_ = MenuPage::Main;
    releasePopups();
    taunt_.release();
    sounds_.stopAll();
}

void Game::completeChapter() {
    if (state_ != GameState::Playing || !player_.isAlive()) return;
    state_ = GameState::ChapterClear;
    stateTimer_ = 0.f;
    releasePopups();
    sounds_.play(chapter_ == 1 ? SoundCue::FakeWin : SoundCue::Chapter);
}

void Game::showFakeVictory() {
    if (state_ != GameState::Playing) return;
    state_ = GameState::FakeVictory;
    releasePopups();
    sounds_.play(SoundCue::FakeWin);
}

void Game::continueChapter() {
    if (state_ != GameState::ChapterClear) return;
    const int deaths = summary_.getChapterDeaths();
    progress_.completeChapter(chapter_, deaths);
    summary_.addChapterClear();
    saveProgress();
    sounds_.play(SoundCue::Save);
    if (chapter_ < 6) {
        loadChapter(chapter_ + 1);
        beginIntro();
        sounds_.play(SoundCue::Chapter);
    } else {
        finalVictory_ = true;
        state_ = GameState::Victory;
        sounds_.play(SoundCue::Victory);
    }
}

void Game::win() {
    if (state_ != GameState::Playing) return;
    if (chapter_ == 6) {
        progress_.completeChapter(6, summary_.getChapterDeaths());
        summary_.addChapterClear();
        saveProgress();
        // hussain: he fell out of the level, now he drops onto the results page
        menuDrop_ = 0.f;
    }
    finalVictory_ = true;
    state_ = GameState::Victory;
    releasePopups();
    sounds_.play(SoundCue::Victory);
}

void Game::handleKey(sf::Keyboard::Key key) {
    if (state_ == GameState::Menu) {
        handleMenuKey(key);
        return;
    }
    if (key == sf::Keyboard::S) {
        toggleSound();
        return;
    }
    if (key == sf::Keyboard::Q) { quit_ = true; return; }
    if (key == sf::Keyboard::M) { returnToMenu(); return; }
    if (key == sf::Keyboard::R) { retry(); return; }
    // hussain: p pauses too, easier to find than esc
    if (key == sf::Keyboard::P) {
        if (state_ == GameState::Playing) pause();
        else if (state_ == GameState::Paused) resume();
        return;
    }
    if (key == sf::Keyboard::Escape) {
        if (state_ == GameState::ChapterIntro) { skipIntro(); return; }
        if (state_ == GameState::Paused) resume();
        else if (state_ == GameState::Credits) state_ = GameState::Victory;
        else pause();
        return;
    }
    if (key != sf::Keyboard::Enter) return;
    if (state_ == GameState::ChapterIntro) skipIntro();
    else if (state_ == GameState::Menu) start();
    else if (state_ == GameState::Paused) resume();
    else if (state_ == GameState::Dead) respawnAfterDeath();
    else if (state_ == GameState::ChapterClear) continueChapter();
    else if (state_ == GameState::FakeVictory) resumeAfterFakeVictory();
    else if (state_ == GameState::Victory) state_ = GameState::Credits;
    else if (state_ == GameState::Credits) returnToMenu();
}

void Game::mouseMoved(const sf::Vector2f& mouse) {
    ui_.setMouse(mouse);
    if (state_ == GameState::Playing && interfacePopupEnabled_) {
        popup_.move(mouse);
        popupSmall_.move(mouse);
    }
    if (state_ == GameState::Playing) taunt_.move(mouse);
}

void Game::mousePressed(const sf::Vector2f& mouse) {
    if (state_ == GameState::Menu) {
        handleMenuClick(mouse);
        return;
    }
    if (state_ == GameState::ChapterIntro) {
        skipIntro();
        return;
    }
    if (state_ == GameState::Playing && taunt_.isDraggable()) {
        if (taunt_.press(mouse)) sounds_.play(SoundCue::Click);
        return;
    }
    if (state_ == GameState::Playing && interfacePopupEnabled_) {
        // small one is drawn on top, so it gets the click first
        if (popupSmall_.press(mouse) || popup_.press(mouse)) sounds_.play(SoundCue::Click);
        return;
    }
    if (state_ == GameState::Playing || state_ == GameState::Dead) return;
    if (state_ == GameState::ChapterClear) {
        // hussain: the clear screen draws its buttons lower than the other screens
        if (sf::FloatRect(290.f, 412.f, 380.f, 44.f).contains(mouse)) continueChapter();
        else if (sf::FloatRect(290.f, 462.f, 380.f, 40.f).contains(mouse)) returnToMenu();
        return;
    }
    if (sf::FloatRect(290.f, 330.f, 380.f, 48.f).contains(mouse)) {
        handleKey(sf::Keyboard::Enter);
    } else if (sf::FloatRect(290.f, 390.f, 380.f, 48.f).contains(mouse)) {
        if (state_ == GameState::Credits) state_ = GameState::Victory;
        else returnToMenu();
    }
}

void Game::mouseReleased() {
    releasePopups();
    taunt_.release();
}
void Game::lostFocus() { mouseReleased(); pause(); }
bool Game::wantsQuit() const { return quit_; }
bool Game::isReady() const { return ui_.isReady(); }
int Game::getCurrentChapter() const { return chapter_; }
sf::FloatRect Game::getPlayerBounds() const { return player_.getBounds(); }
bool Game::isPlayerOnGround() const { return player_.isOnGround(); }
float Game::getBossWarningX() const { return level_.getBoss().getWarningX(); }
BossPhase Game::getBossPhase() const { return level_.getBoss().getPhase(); }
sf::FloatRect Game::getTauntBounds() const { return taunt_.getBounds(); }
const string& Game::getTauntMessage() const { return taunt_.getMessage(); }
int Game::getHighestUnlockedChapter() const { return progress_.getHighestUnlocked(); }
MenuPage Game::getMenuPage() const { return menuPage_; }
bool Game::isSoundMuted() const { return sounds_.isMuted(); }
const RunSummary& Game::getRunSummary() const { return summary_; }

void Game::saveProgress() { progress_.save(savePath_); }

void Game::toggleSound() {
    sounds_.toggleMute();
    progress_.setMuted(sounds_.isMuted());
    saveProgress();
}

void Game::showMenuPage(MenuPage page) {
    menuPage_ = page;
    sounds_.play(SoundCue::Click);
}

void Game::handleMenuKey(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Q) { quit_ = true; return; }
    if (key == sf::Keyboard::Escape) { showMenuPage(MenuPage::Main); return; }
    if (menuPage_ == MenuPage::Main) {
        if (key == sf::Keyboard::Enter) start();
        else if (key == sf::Keyboard::L) showMenuPage(MenuPage::LevelSelect);
        else if (key == sf::Keyboard::O) showMenuPage(MenuPage::Settings);
        return;
    }
    if (menuPage_ == MenuPage::Settings) {
        if (key == sf::Keyboard::S || key == sf::Keyboard::Enter) toggleSound();
        return;
    }
    int chapter = 0;
    if (key == sf::Keyboard::Num1 || key == sf::Keyboard::Numpad1) chapter = 1;
    else if (key == sf::Keyboard::Num2 || key == sf::Keyboard::Numpad2) chapter = 2;
    else if (key == sf::Keyboard::Num3 || key == sf::Keyboard::Numpad3) chapter = 3;
    else if (key == sf::Keyboard::Num4 || key == sf::Keyboard::Numpad4) chapter = 4;
    else if (key == sf::Keyboard::Num5 || key == sf::Keyboard::Numpad5) chapter = 5;
    else if (key == sf::Keyboard::Num6 || key == sf::Keyboard::Numpad6) chapter = 6;
    if (chapter > 0) {
        if (!startChapter(chapter)) sounds_.play(SoundCue::Locked);
    }
}

void Game::handleMenuClick(const sf::Vector2f& mouse) {
    if (menuPage_ == MenuPage::Main) {
        if (sf::FloatRect(290.f, 235.f, 380.f, 46.f).contains(mouse)) start();
        else if (sf::FloatRect(290.f, 293.f, 380.f, 46.f).contains(mouse)) showMenuPage(MenuPage::LevelSelect);
        else if (sf::FloatRect(290.f, 351.f, 380.f, 46.f).contains(mouse)) showMenuPage(MenuPage::Settings);
        else if (sf::FloatRect(290.f, 409.f, 380.f, 46.f).contains(mouse)) quit_ = true;
        return;
    }
    if (menuPage_ == MenuPage::Settings) {
        if (sf::FloatRect(290.f, 285.f, 380.f, 48.f).contains(mouse)) toggleSound();
        else if (sf::FloatRect(290.f, 355.f, 380.f, 48.f).contains(mouse)) showMenuPage(MenuPage::Main);
        return;
    }
    for (int i = 0; i < 6; ++i) {
        const float x = i % 2 == 0 ? 96.f : 492.f;
        const float y = 128.f + (i / 2) * 100.f;
        if (!sf::FloatRect(x, y, 372.f, 88.f).contains(mouse)) continue;
        if (!startChapter(i + 1)) sounds_.play(SoundCue::Locked);
        return;
    }
    if (sf::FloatRect(290.f, 448.f, 380.f, 44.f).contains(mouse)) showMenuPage(MenuPage::Main);
}

void Game::setGhostReplayEnabled(bool on) {
    if (on) enableGhostReplay();
    else disableGhostReplay();
}
void Game::setInterfacePopupEnabled(bool on) {
    if (on) enableInterfacePopup();
    else disableInterfacePopup();
}

void Game::enableGhostReplay() {
    ghostReplayEnabled_ = true;
    attempts_.clear();
    attempts_.startAttempt(player_.getPosition());
    ghost_.reset();
}

void Game::disableGhostReplay() {
    ghostReplayEnabled_ = false;
    attempts_.clear();
    ghost_.reset();
}

void Game::enableInterfacePopup() {
    interfacePopupEnabled_ = true;
    setPopupsEnabled(true);
}

void Game::disableInterfacePopup() {
    interfacePopupEnabled_ = false;
    setPopupsEnabled(false);
}

void Game::setPopupsEnabled(bool on) {
    popup_.setEnabled(on);
    popupSmall_.setEnabled(on);
    // hussain: every fresh attempt secretly picks which box is the real one
    workingPopup_ = rand() % 2;
}

void Game::releasePopups() {
    popup_.release();
    popupSmall_.release();
}

const PopupWindow& Game::getPopup(int index) const { return index == 0 ? popup_ : popupSmall_; }
int Game::getWorkingPopup() const { return workingPopup_; }
void Game::setWorkingPopup(int index) { workingPopup_ = index == 1 ? 1 : 0; }

const char* Game::getDeathHint() const {
    if (chapter_ != 5) return "";
    // on purpose none of these say which box is the real one
    if (deathHint_ == 1) return "no floor there. each popup's x needs two presses, then drop a box low over the gap.";
    if (deathHint_ == 2) return "the boulder rolls in from behind. jump over it when it gets close.";
    if (deathHint_ == 3) return "those spikes are not decoration. jump them.";
    return "";
}

bool Game::hasGhost() const { return ghostReplayEnabled_ && ghost_.isVisible(); }
sf::FloatRect Game::getGhostBounds() const { return ghost_.getBounds(); }
bool Game::hasPopupPlatform() const {
    // both x's have to be pressed, and then only the working box holds you
    if (!interfacePopupEnabled_ || !popup_.isCrossed() || !popupSmall_.isCrossed()) return false;
    return getPopup(workingPopup_).isPlatform();
}
sf::FloatRect Game::getPopupPlatformBounds() const { return getPopup(workingPopup_).getPlatformBounds(); }

void Game::checkPatchMessage() {
    const int count = patches_.getAnnouncementCount();
    if (count == shownPatch_) return;
    shownPatch_ = count;
    // short gameplay hint, version numbers and patch notes stay out of the player's way
    patchMessage_.clear();
    if (player_.areControlsFlipped()) patchMessage_ = "left and right are swapped";
    if (level_.getBaseGravity() != 900.f) {
        if (!patchMessage_.empty()) patchMessage_ += " / ";
        patchMessage_ += "gravity changed";
    }
    patchPopupTimer_ = 3.f;
    sounds_.play(SoundCue::Patch);
}

void Game::update(float dt, bool left, bool right, bool jump) {
    if (dt <= 0.f) return;
    if (dt > 0.05f) dt = 0.05f;
    if (state_ == GameState::Playing || state_ == GameState::Menu || state_ == GameState::ChapterIntro) {
        sceneClock_ += dt;
        if (sceneClock_ > 1000.f) sceneClock_ -= 1000.f;
    }
    const bool endPages = state_ == GameState::Victory || state_ == GameState::Credits || state_ == GameState::Menu;
    if (endPages && menuDrop_ >= 0.f && menuDrop_ < 5.f) menuDrop_ += dt;
    if (state_ == GameState::ChapterIntro) {
        stateTimer_ += dt;
        if (stateTimer_ >= 2.2f) skipIntro();
        return;
    }
    if (state_ == GameState::ChapterClear) { stateTimer_ += dt; return; }
    if (state_ == GameState::Dead) {
        // short red flash, then straight back in
        deathTimer_ -= dt;
        if (deathTimer_ <= 0.f) respawnAfterDeath();
        return;
    }
    if (state_ != GameState::Playing) return;

    summary_.update(dt);
    taunt_.update(dt);
    if (patchPopupTimer_ > 0.f) patchPopupTimer_ -= dt;
    if (ghostReplayEnabled_) {
        attempts_.updateReplay(dt);
        ghost_.setVisible(attempts_.hasGhost());
        if (attempts_.hasGhost()) ghost_.setPosition(attempts_.getGhostPosition());
    }
    const float oldYVelocity = player_.getVelocity().getY();
    player_.handleInput(left, right, jump);
    level_.setInteractionBounds(hasGhost(), getGhostBounds(), hasPopupPlatform(), getPopupPlatformBounds());
    level_.setShield(chapter_ == 6 && taunt_.isDraggable(), taunt_.getBounds());
    level_.update(dt, player_, dev_, patches_);
    if (ghostReplayEnabled_) attempts_.record(dt, player_.getPosition());
    checkPatchMessage();
    if (!player_.isAlive()) {
        // hussain: remember how you died so the chapter 5 hint can fit it
        if (level_.wasLastHitBy(TrapKind::Boulder)) deathHint_ = 2;
        else if (player_.getPosition().getY() > 490.f) deathHint_ = 1;
        else deathHint_ = 3;
        progress_.addDeath();
        summary_.addDeath();
        saveProgress();
        if (ghostReplayEnabled_) attempts_.finishAttempt();
        state_ = GameState::Dead;
        deathTimer_ = 0.6f;
        releasePopups();
        showMessage(dev_.getLastTaunt(), 4.f);
        sounds_.play(SoundCue::Death);
        return;
    }
    if (chapter_ == 6) updateBossTalk();
    if (oldYVelocity >= 0.f && player_.getVelocity().getY() < 0.f) sounds_.play(SoundCue::Jump);

    const LevelEvent event = level_.takeEvent();
    if (event == LevelEvent::Checkpoint) {
        showMessage("checkpoint saved. this one actually works.");
        sounds_.play(SoundCue::Save);
    } else if (event == LevelEvent::FakeCheckpoint || event == LevelEvent::FakeExit) {
        if (event == LevelEvent::FakeExit)
            showMessage(dev_.getLastTaunt() + "  (read the timer below)", 6.5f);
        else
            showMessage(dev_.getLastTaunt());
        sounds_.play(SoundCue::FakeWin);
        if (event == LevelEvent::FakeExit && chapter_ == 3) showFakeVictory();
    } else if (event == LevelEvent::RealExit) completeChapter();
    else if (event == LevelEvent::BossWin) win();
}

void Game::updateBossTalk() {
    // hussain: every blocked beam makes him a bit less confused and a lot more angry
    if (level_.takeBossBlocked()) {
        const char* moods[8] = {
            "wait. what?",
            "huh. is that... my message box?",
            "that box is for my words. not for blocking.",
            "ok who told you that was a shield",
            "stop. stop doing that.",
            "STOP BLOCKING MY BEAM WITH MY OWN TAUNTS",
            "I WROTE THAT BOX. GIVE IT BACK.",
            "THATS IT. IM PULLING THE PLUG ON THIS BUILD."
        };
        int index = level_.getBoss().getBlocks() - 1;
        if (index < 0) index = 0;
        if (index > 7) index = 7;
        showMessage(moods[index], 4.f);
        sounds_.play(SoundCue::Click);
    } else if (level_.takeBossLockedOn()) {
        showMessage("ok no more missing. its locked on you now.", 4.f);
    }
    const BossPhase phase = level_.getBoss().getPhase();
    if (phase == bossPhaseSeen_) return;
    bossPhaseSeen_ = phase;
    if (phase == BossPhase::Glitch) {
        taunt_.setDraggable(false);
        showMessage("wait. what are you doing to my build", 4.f);
        sounds_.play(SoundCue::Patch);
    } else if (phase == BossPhase::Fight) {
        showMessage("fine. ill delete you myself.", 5.f);
    } else if (phase == BossPhase::Outro) {
        showMessage("i will be back lil bro", 8.f);
        sounds_.play(SoundCue::Death);
    }
}

void Game::drawChapterPips(sf::RenderTarget& target) const {
    for (int i = 0; i < 6; ++i) {
        const float x = 360.f + i * 22.f;
        const bool current = (i + 1) == chapter_;
        const bool done = progress_.isCompleted(i + 1);
        sf::Color fill(70, 70, 90);
        if (done) fill = sf::Color(103, 234, 194);
        if (current) fill = sf::Color(255, 210, 110);
        ui_.box(target, x, 38.f, 16.f, 10.f, fill);
        if (current) ui_.box(target, x - 1.f, 37.f, 18.f, 12.f, sf::Color(255, 255, 255, 80));
    }
}

void Game::drawEnvThumb(sf::RenderTarget& target, int chapter, float x, float y, float w, float h) const {
    ui_.box(target, x, y, w, h, sf::Color(12, 16, 24));
    if (chapter == 1) {
        ui_.box(target, x + 2, y + 2, w - 4, h * 0.55f, sf::Color(110, 200, 230));
        ui_.box(target, x + 2, y + h * 0.55f, w - 4, h * 0.45f - 2, sf::Color(62, 150, 72));
        ui_.box(target, x + w * 0.18f, y + h * 0.28f, 10, h * 0.4f, sf::Color(22, 90, 44));
        ui_.box(target, x + w * 0.55f, y + 8, 12, 12, sf::Color(255, 230, 120));
    } else if (chapter == 2) {
        ui_.box(target, x + 2, y + 2, w - 4, h - 4, sf::Color(48, 24, 22));
        ui_.box(target, x + w * 0.22f, y + h * 0.2f, 12, h * 0.6f, sf::Color(255, 110, 50));
        ui_.box(target, x + w * 0.55f, y + h * 0.28f, 12, h * 0.5f, sf::Color(255, 150, 70));
    } else if (chapter == 3) {
        ui_.box(target, x + 2, y + 2, w - 4, h - 4, sf::Color(18, 14, 42));
        ui_.box(target, x + 8, y + 8, 10, h - 16, sf::Color(70, 60, 130));
        ui_.box(target, x + 24, y + 8, 10, h - 16, sf::Color(90, 70, 170));
        ui_.box(target, x + 40, y + 8, 10, h - 16, sf::Color(70, 60, 130));
    } else if (chapter == 4) {
        ui_.box(target, x + 2, y + 2, w - 4, h - 4, sf::Color(28, 52, 54));
        ui_.box(target, x + 10, y + 10, w - 20, 6, sf::Color(140, 200, 190));
        ui_.box(target, x + 18, y + 20, 8, h * 0.45f, sf::Color(90, 120, 120));
    } else if (chapter == 5) {
        ui_.box(target, x + 2, y + 2, w - 4, h - 4, sf::Color(20, 80, 150));
        ui_.box(target, x + 10, y + 10, w * 0.55f, h * 0.4f, sf::Color(210, 220, 235));
        ui_.box(target, x + 10, y + 10, w * 0.55f, 8, sf::Color(50, 90, 170));
        ui_.box(target, x + 2, y + h - 12, w - 4, 10, sf::Color(24, 48, 80));
    } else {
        ui_.box(target, x + 2, y + 2, w - 4, h - 4, sf::Color(10, 8, 24));
        ui_.box(target, x + w * 0.32f, y + h * 0.28f, 18, 18, sf::Color(70, 210, 255));
        ui_.box(target, x + 8, y + h * 0.7f, w - 16, 6, sf::Color(50, 120, 180));
    }
}

void Game::drawHud(sf::RenderTarget& target) const {
    const BossPhase phase = level_.getBoss().getPhase();
    if (chapter_ == 6 && (phase == BossPhase::Fight || phase == BossPhase::Outro || phase == BossPhase::Done)) {
        // the hud got deleted with everything else, only the dev talks now
        taunt_.draw(target, ui_, true);
        return;
    }
    ui_.box(target, 0.f, 0.f, 960.f, 60.f, sf::Color(19, 16, 29, 240));
    ui_.text(target, level_.getName(), 24.f, 8.f, 18, sf::Color(210, 185, 255));
    ui_.text(target, LevelBuilder::environmentName(chapter_), 24.f, 32.f, 12, sf::Color(140, 170, 185));
    drawChapterPips(target);
    ui_.text(target, "deaths: " + to_string(player_.getDeathCount()), 630.f, 15.f, 18);
    ui_.text(target, sounds_.isMuted() ? "s: sound off" : "s: sound on", 790.f, 18.f, 13);
    if (state_ == GameState::Playing && patchPopupTimer_ > 0.f
        && patches_.getActiveCount() > 0 && !patchMessage_.empty()) {
        ui_.text(target, patchMessage_, 724.f, 70.f, 13, sf::Color(225, 195, 230));
    }
    if (state_ == GameState::Playing && level_.hasBetrayed() && level_.getBetrayalSecondsLeft() > 0.f) {
        const int secs = static_cast<int>(level_.getBetrayalSecondsLeft() + 0.95f);
        ui_.box(target, 24.f, 130.f, 912.f, 46.f, sf::Color(54, 38, 22, 235));
        ui_.text(target, "trap in ~" + to_string(secs) + "s — " + level_.getBetrayalHint(), 36.f, 142.f, 14,
                 sf::Color(255, 210, 140));
    }
    ui_.text(target, "arrows / a d move   space / w jump   p or esc pause   r restart   m menu", 24.f, 520.f, 13,
             sf::Color(175, 165, 195));
    taunt_.draw(target, ui_, dev_.getMood() >= 4 || (chapter_ == 6 && level_.getBoss().getBlocks() >= 4));
}

void Game::drawGlitch(sf::RenderTarget& target, float progress) const {
    // hussain: the build falls apart in chunks, everything above the floor goes black
    const float cell = 16.f;
    const int frame = static_cast<int>(sceneClock_ * 20.f);
    sf::VertexArray quads(sf::Quads);
    for (int gy = 0; gy < 30; ++gy) {
        for (int gx = 0; gx < 60; ++gx) {
            const unsigned int hash = (static_cast<unsigned int>(gx) * 73856093u)
                ^ (static_cast<unsigned int>(gy) * 19349663u);
            // lower rows hold on a little longer so it eats the screen from the top
            const float order = (hash % 1000) / 1000.f * 0.8f + gy / 30.f * 0.2f;
            float x = gx * cell;
            float y = gy * cell;
            sf::Color color = sf::Color::Black;
            if (order < progress - 0.08f) {
                color = sf::Color::Black;
            } else if (order < progress) {
                // pixels that just died fall away before they go black
                const float fall = (progress - order) / 0.08f;
                y += fall * 40.f;
                color = (gx + gy + frame) % 3 == 0 ? sf::Color(255, 60, 200) : sf::Color(20, 20, 30);
            } else if (order < progress + 0.05f) {
                // about to go, flickers glitch colours first
                if ((gx * 7 + gy * 3 + frame) % 4 != 0) continue;
                color = (frame + gx) % 2 == 0 ? sf::Color(80, 255, 240, 200) : sf::Color(255, 60, 200, 200);
                x += ((frame + gy) % 3 - 1) * 6.f;
            } else {
                continue;
            }
            quads.append(sf::Vertex(sf::Vector2f(x, y), color));
            quads.append(sf::Vertex(sf::Vector2f(x + cell, y), color));
            quads.append(sf::Vertex(sf::Vector2f(x + cell, y + cell), color));
            quads.append(sf::Vertex(sf::Vector2f(x, y + cell), color));
        }
    }
    target.draw(quads);
    // a couple of torn scanlines while it is still mostly there
    if (progress < 0.7f) {
        for (int i = 0; i < 4; ++i) {
            const float y = static_cast<float>((frame * 37 + i * 113) % 470);
            ui_.box(target, static_cast<float>((frame * 13 + i * 50) % 60) - 30.f, y, 960.f, 4.f,
                    sf::Color(255, 60, 200, 110));
        }
    }
}

void Game::drawClearScreen(sf::RenderTarget& target) const {
    // this is the REAL clear. fake victory still uses the lying congratulations card
    ui_.box(target, 0, 0, 960, 540, sf::Color(6, 18, 16, 210));
    const float pulse = 0.5f + 0.5f * sin(stateTimer_ * 4.f);
    const sf::Color mint(static_cast<sf::Uint8>(90 + pulse * 40), 255, static_cast<sf::Uint8>(180 + pulse * 40));
    for (int i = 0; i < 24; ++i) {
        const float x = fmod(40.f + i * 73.f + stateTimer_ * 90.f, 960.f);
        const float y = fmod(30.f + i * 47.f + stateTimer_ * 70.f, 520.f);
        ui_.box(target, x, y, 8, 8, i % 2 == 0 ? mint : sf::Color(255, 220, 110));
    }
    ui_.box(target, 150, 70, 660, 400, sf::Color(8, 28, 26));
    ui_.box(target, 158, 78, 644, 384, sf::Color(18, 52, 48));
    ui_.box(target, 158, 78, 644, 10, mint);
    ui_.centeredText(target, "CHAPTER " + to_string(chapter_) + " CLEARED", 480, 110, 36, mint);
    ui_.centeredText(target, level_.getName(), 480, 162, 18, sf::Color(220, 255, 236));
    ui_.centeredText(target, "this one counted. the door was real.", 480, 204, 16, sf::Color(180, 230, 210));
    const int deaths = summary_.getChapterDeaths();
    string rating = deaths == 0 ? "clean run. suspicious but logged." :
        (deaths < 5 ? "you suffered a normal amount." : "you paid in deaths. chapter still counts.");
    ui_.centeredText(target, "chapter deaths: " + to_string(deaths), 480, 250, 18, sf::Color(255, 236, 170));
    ui_.centeredText(target, rating, 480, 284, 14, sf::Color(167, 210, 196));
    if (chapter_ < 6) {
        ui_.centeredText(target, string("next world: ") + LevelBuilder::environmentName(chapter_ + 1),
                         480, 312, 14, mint);
        drawEnvThumb(target, chapter_ + 1, 380, 332, 200, 70);
    } else {
        ui_.centeredText(target, "hotfix complete. credits inbound.", 480, 318, 14, mint);
    }
    ui_.menuButton(target, "CONTINUE", "ENT", 290, 412, 380, 44, true);
    ui_.menuButton(target, "MAIN MENU", "M", 290, 462, 380, 40);
}

void Game::drawIntro(sf::RenderTarget& target) const {
    const float t = stateTimer_;
    const float curtain = t < 0.7f ? 1.f : (t > 2.0f ? 0.f : 1.f - (t - 0.7f) / 1.3f);
    sf::Color accent(103, 234, 194);
    if (chapter_ == 1) accent = sf::Color(120, 220, 140);
    else if (chapter_ == 2) accent = sf::Color(255, 140, 80);
    else if (chapter_ == 3) accent = sf::Color(180, 130, 255);
    else if (chapter_ == 4) accent = sf::Color(90, 210, 190);
    else if (chapter_ == 5) accent = sf::Color(80, 160, 230);
    else accent = sf::Color(80, 220, 255);
    ui_.box(target, 0, 0, 480.f * curtain, 540, sf::Color(8, 10, 18));
    ui_.box(target, 960.f - 480.f * curtain, 0, 480.f * curtain, 540, sf::Color(8, 10, 18));
    ui_.centeredText(target, "CHAPTER " + to_string(chapter_), 480, 160, 22, accent);
    ui_.centeredText(target, LevelBuilder::environmentName(chapter_), 480, 210, 36, sf::Color(240, 245, 250));
    ui_.centeredText(target, level_.getName(), 480, 270, 16, sf::Color(160, 180, 190));
    ui_.centeredText(target, "enter / click to skip", 480, 460, 14, sf::Color(140, 150, 160));
}

void Game::drawScreen(sf::RenderTarget& target) const {
    if (state_ == GameState::ChapterIntro) {
        drawIntro(target);
        return;
    }
    // every menu screen gets the same landscape, not a dim copy of gameplay
    ui_.menuBackdrop(target, sceneClock_);
    if (state_ == GameState::Menu) {
        drawMenu(target);
        drawMenuPlayer(target);
        return;
    }
    if (state_ == GameState::ChapterClear) {
        drawClearScreen(target);
        return;
    }
    const sf::Color accent = state_ == GameState::Dead ? sf::Color(245, 155, 139) : sf::Color(103, 234, 194);
    ui_.text(target, "RB / MAXXING", 26, 22, 12, sf::Color(112, 178, 180));
    ui_.text(target, "TRUST NOTHING. RETRY EVERYTHING.", 700, 22, 11, sf::Color(112, 178, 180));
    // a solid inset panel keeps scenery out of the words
    ui_.box(target, 184, 67, 592, 247, sf::Color(7, 17, 30));
    ui_.box(target, 180, 63, 592, 247, sf::Color(27, 46, 62));
    ui_.box(target, 184, 67, 584, 239, sf::Color(13, 28, 44));
    ui_.box(target, 184, 67, 584, 3, accent);
    ui_.centeredText(target, level_.getName(), 480, 86, 12, sf::Color(140, 170, 185));
    string title;
    string line;
    string detail;
    string first;
    string second = "MAIN MENU";
    if (state_ == GameState::Paused) {
        title = "PAUSED";
        line = "fine. the traps can wait.";
        detail = "take a breath. the traps can wait.";
        first = "KEEP GOING";
    } else if (state_ == GameState::FakeVictory) {
        title = "congratulations!";
        line = "you won. please stop looking at the level.";
        detail = "victory status: extremely real";
        first = "ACCEPT VICTORY";
    } else if (state_ == GameState::Victory) {
        title = finalVictory_ ? "the final hotfix" : "current build cleared";
        line = finalVictory_ ? "you stomped the dev. he says hell be back." : "all 3 chapters done. dev is making more.";
        detail = "run deaths: " + to_string(summary_.getRunDeaths()) + " / retries: "
                 + to_string(summary_.getRetries()) + " / time: "
                 + to_string(static_cast<int>(summary_.getPlayTime())) + "s";
        first = "CREDITS";
    } else if (state_ == GameState::Credits) {
        title = "blame these people";
        line = "hussain / movement and physical world";
        detail = "arsalan / traps patches and level design";
        first = "MAIN MENU";
        second = "BACK TO RESULTS";
    }
    ui_.centeredText(target, title, 483, 120, 32, sf::Color(5, 14, 25));
    ui_.centeredText(target, title, 480, 116, 32, accent);
    // credits lines all use the same size and colour so nobody's name stands out
    const bool credits = state_ == GameState::Credits;
    const unsigned int lineSize = (credits || line.size() > 50) ? 13 : 16;
    ui_.centeredText(target, line, 480, credits ? 187.f : 180.f, lineSize, sf::Color(220, 230, 232));
    ui_.centeredText(target, detail, 480, 218, 13, credits ? sf::Color(220, 230, 232) : sf::Color(140, 170, 185));
    if (state_ == GameState::Credits) {
        ui_.centeredText(target, "abdullah / screens sound and integration", 480, 249, 13, sf::Color(220, 230, 232));
        ui_.centeredText(target, "chapters cleared: " + to_string(summary_.getChaptersCleared())
            + " / font: dejavu sans mono", 480, 279, 13, sf::Color(220, 230, 232));
    }
    ui_.menuButton(target, first, "ENT", 290, 330, 380, 48, true);
    ui_.menuButton(target, second, state_ == GameState::Credits ? "ESC" : "M", 290, 390, 380, 48);
    ui_.centeredText(target, sounds_.isMuted() ? "S / SOUND OFF" : "S / SOUND ON", 480, 458, 11, sf::Color(140, 170, 185));
    ui_.centeredText(target, "a game with your best interests at heart. allegedly.", 480, 507, 12, sf::Color(167, 150, 176));
    if (state_ == GameState::Victory || state_ == GameState::Credits) drawMenuPlayer(target);
}

void Game::drawMenuPlayer(sf::RenderTarget& target) const {
    // hussain: the player is on every menu page. after beating the dev he lives on the right side,
    // and on the results page he falls in from the top, straight out of the hole in the floor
    const bool beatenDev = progress_.isCompleted(6);
    const float x = beatenDev ? 812.f : 186.f;
    float y = 432.f;
    if (beatenDev && menuDrop_ >= 0.f) {
        y = -60.f + 700.f * menuDrop_ * menuDrop_;
        if (y > 432.f) y = 432.f;
    }
    assets_.draw(target, Art::Player, sf::FloatRect(x, y, 39.f, 50.f));
}

void Game::drawMenu(sf::RenderTarget& target) const {
    ui_.text(target, "RB / MAXXING", 26.f, 22.f, 12, sf::Color(112, 178, 180));
    ui_.text(target, "6 CHAPTERS / ZERO REFUNDS", 714.f, 22.f, 12, sf::Color(112, 178, 180));
    ui_.centeredText(target, "a game with your best interests at heart. allegedly.",
                     480.f, 507.f, 12, sf::Color(167, 150, 176));
    if (menuPage_ == MenuPage::Main) {
        ui_.centeredText(target, "TRUST NOTHING. RETRY EVERYTHING.", 480.f, 57.f, 12, sf::Color(129, 205, 191));
        ui_.centeredText(target, "RAGEBAIT", 484.f, 87.f, 58, sf::Color(6, 15, 28));
        ui_.centeredText(target, "RAGEBAIT", 480.f, 81.f, 58, sf::Color(219, 248, 220));
        ui_.centeredText(target, "M A X X I N G", 482.f, 148.f, 27, sf::Color(6, 15, 28));
        ui_.centeredText(target, "M A X X I N G", 480.f, 144.f, 27, sf::Color(245, 155, 139));
        ui_.centeredText(target, "DEATHS " + to_string(progress_.getTotalDeaths())
                 + "   /   RETRIES " + to_string(progress_.getTotalRetries()),
                 480.f, 198.f, 12, sf::Color(140, 170, 185));
        int chapter = progress_.getHighestUnlocked();
        if (chapter > 6) chapter = 6;
        ui_.menuButton(target, "PLAY / CHAPTER " + to_string(chapter), "ENT", 290.f, 235.f, 380.f, 46.f, true);
        ui_.menuButton(target, "CHAPTER SELECT", "L", 290.f, 293.f, 380.f, 46.f);
        ui_.menuButton(target, "SETTINGS", "O", 290.f, 351.f, 380.f, 46.f);
        ui_.menuButton(target, "QUIT WHILE YOU CAN", "Q", 290.f, 409.f, 380.f, 46.f);
        assets_.draw(target, Art::Spike, sf::FloatRect(711.f, 458.f, 56.f, 24.f));
        ui_.text(target, "probably safe", progress_.isCompleted(6) ? 800.f : 160.f, 407.f, 10,
                 sf::Color(113, 154, 162));
        return;
    }
    if (menuPage_ == MenuPage::Settings) {
        ui_.centeredText(target, "SETTINGS", 480, 118, 40, sf::Color(219, 248, 220));
        ui_.centeredText(target, "these buttons are legally required to work", 480, 194, 15, sf::Color(140, 170, 185));
        ui_.centeredText(target, "your preferences are saved automatically", 480, 237, 12, sf::Color(140, 170, 185));
        ui_.menuButton(target, sounds_.isMuted() ? "SOUND / OFF" : "SOUND / ON", "S", 290.f, 285.f, 380.f, 48.f, true);
        ui_.menuButton(target, "BACK", "ESC", 290.f, 355.f, 380.f, 48.f);
        return;
    }
    ui_.box(target, 70, 52, 820, 382, sf::Color(7, 18, 28, 230));
    ui_.box(target, 74, 56, 812, 4, sf::Color(103, 234, 194));
    ui_.centeredText(target, "PICK YOUR SUFFERING", 480, 68, 28, sf::Color(219, 248, 220));
    ui_.centeredText(target, "six worlds. none of them like you.", 480, 102, 13, sf::Color(140, 170, 185));
    const char* shortName[6] = {
        "FALSE GARDEN", "FOUNDRY", "SERVERS", "PLANT", "DESKTOP", "CORE"
    };
    for (int i = 0; i < 6; ++i) {
        const int chapter = i + 1;
        const float x = i % 2 == 0 ? 96.f : 492.f;
        const float y = 128.f + (i / 2) * 100.f;
        const bool unlocked = progress_.isUnlocked(chapter);
        const bool cleared = progress_.isCompleted(chapter);
        ui_.box(target, x + 4, y + 6, 364, 82, sf::Color(6, 12, 20));
        ui_.box(target, x, y, 372, 88, unlocked ? sf::Color(36, 62, 70) : sf::Color(24, 32, 42));
        ui_.box(target, x + 4, y + 4, 364, 80, sf::Color(16, 28, 40));
        ui_.box(target, x + 10, y + 12, 80, 64, sf::Color(8, 14, 22));
        drawEnvThumb(target, chapter, x + 14, y + 16, 72, 56);
        ui_.text(target, string("0") + to_string(chapter), x + 104, y + 16, 18,
                 unlocked ? sf::Color(103, 234, 194) : sf::Color(90, 100, 120));
        ui_.text(target, shortName[i], x + 140, y + 18, 18, sf::Color(230, 238, 242));
        string status = "LOCKED";
        sf::Color statusColor(140, 150, 165);
        if (cleared) { status = "CLEARED"; statusColor = sf::Color(103, 234, 194); }
        else if (unlocked) { status = "OPEN"; statusColor = sf::Color(255, 210, 120); }
        ui_.text(target, status, x + 104, y + 48, 14, statusColor);
    }
    ui_.menuButton(target, "BACK", "ESC", 290.f, 448.f, 380.f, 44.f);
}

void Game::draw(sf::RenderTarget& target) const {
    level_.draw(target);
    if (state_ == GameState::Playing) {
        // little signs are part of the joke, none of these labels change collision
        if (chapter_ == 4) {
            if (!hasGhost()) ui_.text(target, "stand on plate, press R. let your ghost hold it.", 180, 335, 12);
            ui_.text(target, level_.isGhostDoorOpen() ? "door open" : "needs a helper", 608, 190, 12);
        } else if (chapter_ == 5) {
            // hussain: nothing on screen until you die once
            ui_.text(target, getDeathHint(), 40, 346, 12);
        } else if (chapter_ == 6) {
            const DeveloperBoss& boss = level_.getBoss();
            if (boss.getPhase() == BossPhase::Beams) {
                ui_.centeredText(target, "the beam follows you. you cannot outrun it.", 480, 300, 13,
                                 sf::Color(255, 200, 170));
                // a nudge only after it has killed you a couple of times
                if (summary_.getChapterDeaths() >= 2 && boss.getBlocks() == 0)
                    ui_.centeredText(target, "psst. that message box up there looks pretty solid...", 480, 322, 12,
                                     sf::Color(170, 230, 255));
            } else if (boss.getPhase() == BossPhase::Fight) {
                ui_.centeredText(target, "jump his code. land on his head.", 480, 300, 13, sf::Color(150, 150, 160));
            }
            // his projectiles carry the actual code he throws at you
            for (int i = 0; i < DeveloperBoss::MAX_SHOTS; ++i) {
                if (!boss.isShotActive(i)) continue;
                const sf::FloatRect shot = boss.getShotBounds(i);
                ui_.text(target, boss.getShotText(i), shot.left + 7.f, shot.top + 1.f, 12, sf::Color(255, 190, 200));
            }
        } else if (!level_.hasBetrayed()) {
            ui_.text(target, chapter_ == 2 ? "save + shortcut ->" : "totally safe ->", 532.f, 402.f, 11,
                     sf::Color(185, 205, 190));
            ui_.text(target, "finish", 800.f, 395.f, 12, sf::Color(150, 240, 170));
        } else {
            ui_.text(target, "actual exit ->", 790.f, 385.f, 12, sf::Color(245, 150, 185));
        }
    }
    if (state_ != GameState::Menu && state_ != GameState::ChapterIntro) player_.draw(target);
    if (hasGhost()) ghost_.draw(target);
    if (interfacePopupEnabled_ && state_ != GameState::Menu) {
        popup_.draw(target, ui_);
        popupSmall_.draw(target, ui_);
    }
    if (state_ != GameState::Menu) drawHud(target);
    if (chapter_ == 6 && state_ != GameState::Menu && level_.getBoss().getPhase() == BossPhase::Glitch) {
        // everything above the floor dissolves, then you and the dev's words get drawn back on top
        drawGlitch(target, level_.getBoss().getPhaseProgress() * 1.12f);
        player_.draw(target);
        taunt_.draw(target, ui_, true);
    }
    if (state_ == GameState::Dead) {
        // no death popup anymore, just a red flash before the respawn
        const float flash = deathTimer_ > 0.f ? deathTimer_ / 0.6f : 0.f;
        ui_.box(target, 0, 0, 960, 540, sf::Color(200, 20, 40, static_cast<sf::Uint8>(110.f * flash)));
        return;
    }
    if (state_ != GameState::Playing) drawScreen(target);
}

GameState Game::getState() const { return state_; }
