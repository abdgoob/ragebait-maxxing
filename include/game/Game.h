#pragma once

#include "developer/DeveloperDirector.h"
#include "patches/PatchManager.h"
#include "stubs/Level.h"
#include "stubs/Player.h"
#include "audio/SoundSystem.h"
#include "game/AttemptRecorder.h"
#include "game/ProgressSave.h"
#include "game/GhostReplay.h"
#include "game/RunSummary.h"
#include "ui/GameUI.h"
#include "ui/PopupWindow.h"
#include "ui/TauntBox.h"

using namespace std;

enum class GameState {
    Menu,
    ChapterIntro,
    Playing,
    Paused,
    Dead,
    ChapterClear,
    FakeVictory,
    Victory,
    Credits
};

enum class MenuPage {
    Main,
    LevelSelect,
    Settings
};

// abdullah flow and screens, world stuff stays in level and player

class Game {
public:
    Game();
    explicit Game(const string& assetFolder);
    Game(const string& assetFolder, const string& savePath);
    ~Game();

    void start();
    bool startChapter(int chapter);
    void pause();
    void resume();
    void retry();
    void returnToMenu();
    void continueChapter();
    void completeChapter();
    void showFakeVictory();
    void win();

    void handleKey(sf::Keyboard::Key key);
    void mouseMoved(const sf::Vector2f& mouse);
    void mousePressed(const sf::Vector2f& mouse);
    void mouseReleased();
    void lostFocus();
    bool wantsQuit() const;
    bool isReady() const;
    int getCurrentChapter() const;
    sf::FloatRect getPlayerBounds() const;
    bool isPlayerOnGround() const;
    float getBossWarningX() const;
    BossPhase getBossPhase() const;
    sf::FloatRect getTauntBounds() const;
    const string& getTauntMessage() const;
    int getHighestUnlockedChapter() const;
    MenuPage getMenuPage() const;
    bool isSoundMuted() const;
    const RunSummary& getRunSummary() const;

    // hooks for hussain's ghost switches and chapter 5 platforms
    void setGhostReplayEnabled(bool on);
    void setInterfacePopupEnabled(bool on);
    void enableGhostReplay();
    void disableGhostReplay();
    void enableInterfacePopup();
    void disableInterfacePopup();
    bool hasGhost() const;
    sf::FloatRect getGhostBounds() const;
    bool hasPopupPlatform() const;
    sf::FloatRect getPopupPlatformBounds() const;
    // chapter 5 has two popups (0 big, 1 small), only one of them works per attempt
    const PopupWindow& getPopup(int index) const;
    int getWorkingPopup() const;
    void setWorkingPopup(int index);
    // hussain: chapter 5 hint, empty until you die once, then it fits how you died
    const char* getDeathHint() const;

    void update(float dt, bool left, bool right, bool jump);
    void draw(sf::RenderTarget& target) const;
    GameState getState() const;

private:
    AssetManager assets_; // first member so textures outlive every object using them
    Player player_;
    Level level_;
    DeveloperDirector dev_;
    PatchManager patches_;
    GameState state_;
    int chapter_;
    GameUI ui_;
    SoundSystem sounds_;
    AttemptRecorder attempts_;
    GhostReplay ghost_;
    PopupWindow popup_;
    PopupWindow popupSmall_;
    TauntBox taunt_;
    ProgressSave progress_;
    RunSummary summary_;
    string savePath_;
    bool quit_;
    bool finalVictory_;
    bool ghostReplayEnabled_;
    bool interfacePopupEnabled_;
    int shownPatch_;
    float patchPopupTimer_;
    float stateTimer_;
    float sceneClock_;
    float deathTimer_;
    float menuDrop_; // below 0 means no drop playing on the menu
    int workingPopup_; // 0 big box, 1 small box
    int deathHint_;    // 0 none yet, 1 fell in the gap, 2 boulder, 3 spikes
    BossPhase bossPhaseSeen_;
    string patchMessage_;
    MenuPage menuPage_;

    void loadChapter(int n);
    void saveProgress();
    void toggleSound();
    void showMenuPage(MenuPage page);
    void handleMenuKey(sf::Keyboard::Key key);
    void handleMenuClick(const sf::Vector2f& mouse);
    void showMessage(const string& words);
    void showMessage(const string& words, float seconds);
    void resumeAfterFakeVictory();
    // hussain: dying puts you straight back at the checkpoint or the start, no popup
    void respawnAfterDeath();
    void setPopupsEnabled(bool on);
    void releasePopups();
    void drawMenuPlayer(sf::RenderTarget& target) const;
    void updateBossTalk();
    void drawGlitch(sf::RenderTarget& target, float progress) const;
    void checkPatchMessage();
    void beginIntro();
    void skipIntro();
    void drawHud(sf::RenderTarget& target) const;
    void drawChapterPips(sf::RenderTarget& target) const;
    void drawScreen(sf::RenderTarget& target) const;
    void drawClearScreen(sf::RenderTarget& target) const;
    void drawIntro(sf::RenderTarget& target) const;
    void drawMenu(sf::RenderTarget& target) const;
    void drawEnvThumb(sf::RenderTarget& target, int chapter, float x, float y, float w, float h) const;

    Game(const Game& other);
    Game& operator=(const Game& other);
};


