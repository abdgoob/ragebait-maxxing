#include "game/Game.h"
#include "levels/LevelBuilder.h"
#include <cstdio>
#include <cstring>

void check(bool ok, const char* message);
void snapshot(Game& game, sf::RenderTexture& target, const string& name);
void checkFrozenScreen(Game& game, sf::RenderTexture& target);
void setupPopupBridge(Game& game, float left, float top);
void setupBothPopups(Game& game, float left, float top);

// hussain: a player who keeps away from the warning lane, cornered at a wall they run through it
// while it is still only a warning
static void dodgeStep(Level& level, Player& player, int& dir) {
    const sf::FloatRect p = player.getBounds();
    const float lane = level.getBoss().getWarningX() + 38.f;
    const float me = p.left + p.width * 0.5f;
    const bool cornered = (dir < 0 && p.left < 4.f) || (dir > 0 && p.left + p.width > 956.f);
    if (cornered) dir = -dir;
    else if (dir == 0 && me - lane < 150.f && lane - me < 150.f) dir = me >= lane ? 1 : -1;
    else if (dir != 0 && (me - lane > 220.f || lane - me > 220.f)) dir = 0;
    player.handleInput(dir < 0, dir > 0, false);
}

static void skipIntro(Game& game) {
    if (game.getState() == GameState::ChapterIntro) game.handleKey(sf::Keyboard::Enter);
}

void checkLaterChapters(sf::RenderTexture& target) {
    const char* save = "later_chapter_test_save.txt";
    ProgressSave progress;
    progress.unlockChapter(6);
    progress.setMuted(true);
    check(progress.save(save), "later chapter test save");
    Game game("assets/", save);
    check(!game.startChapter(7), "out of range chapter never loads a fallback layout");
    check(game.startChapter(4), "unlocked ghost chapter starts");
    skipIntro(game);
    snapshot(game, target, "chapter4");
    for (int i = 0; i < 40; ++i) game.update(1.f / 60, false, true, false);
    for (int i = 0; i < 20; ++i) game.update(1.f / 60, false, false, false);
    check(game.getPlayerBounds().left >= 200 && game.getPlayerBounds().left < 290, "recorded attempt ends on plate");
    game.retry();
    check(game.hasGhost(), "chapter four automatically records and replays attempts");
    game.pause();
    checkFrozenScreen(game, target);
    game.resume();
    bool jump = false;
    for (int i = 0; i < 600 && game.getState() == GameState::Playing; ++i) {
        if (jump && game.isPlayerOnGround()) jump = false;
        if (i == 49 || i == 87 || i == 173 || i == 238) jump = true;
        game.update(1.f / 60, false, true, jump);
    }
    check(game.getState() == GameState::ChapterClear, "real ghost holds plate while player passes door and exits");
    game.continueChapter();
    skipIntro(game);
    check(game.getCurrentChapter() == 5 && !game.hasGhost(), "chapter five clears ghost and starts popup");
    snapshot(game, target, "chapter5");
    setupPopupBridge(game, 380.f, 420.f);
    check(game.hasPopupPlatform(), "chapter five popup automatically enabled and droppable");
    game.retry();
    check(!game.hasPopupPlatform(), "retry removes old popup placement");
    check(game.getDeathHint()[0] == '\0', "chapter five shows no hint before the first death");
    // jump the spike with no bridge and fall in the gap
    for (int i = 0; i < 400 && game.getState() == GameState::Playing; ++i)
        game.update(1.f / 60, false, true, game.getPlayerBounds().left > 270.f && game.getPlayerBounds().left < 330.f);
    check(game.getState() == GameState::Dead && strstr(game.getDeathHint(), "two presses") != 0,
          "falling in the chapter five gap gives the popup hint");
    for (int i = 0; i < 60 && game.getState() == GameState::Dead; ++i) game.update(1.f / 60, false, false, false);
    check(game.getDeathHint()[0] != '\0', "death hint stays up after respawning");
    // drop both boxes on the same spot without knowing which one is real, only that one holds
    setupBothPopups(game, 380.f, 420.f);
    check(game.hasPopupPlatform(), "retry restores a usable popup");
    for (int real = 0; real < 2; ++real) {
        game.setWorkingPopup(real);
        const sf::FloatRect solid = game.getPopupPlatformBounds();
        const sf::FloatRect expected = game.getPopup(real).getPlatformBounds();
        check(solid.left == expected.left && solid.width == expected.width,
              "with both boxes down only the real one is solid");
    }
    // big box for the scripted jumps below, the small one needs later jumps
    game.setWorkingPopup(0);
    snapshot(game, target, "chapter5_bridge");
    int jumpCount = 0;
    jump = false;
    for (int i = 0; i < 600 && game.getState() == GameState::Playing; ++i) {
        const sf::FloatRect box = game.getPlayerBounds();
        if (jumpCount == 0 && box.left > 270) { jump = true; ++jumpCount; }
        if (jumpCount == 1 && box.left > 470) jump = false;
        if (jumpCount == 1 && box.left > 650) { jump = true; ++jumpCount; }
        if (jumpCount == 2 && box.left > 810) jump = false;
        game.update(1.f / 60, false, true, jump);
    }
    check(game.getState() == GameState::ChapterClear, "popup bridge and two jumps reach the real chapter five exit");
    game.continueChapter();
    skipIntro(game);
    check(game.getCurrentChapter() == 6 && !game.hasPopupPlatform(), "chapter six clears popup state");
    snapshot(game, target, "chapter6");
    game.pause();
    checkFrozenScreen(game, target);
    game.resume();
    // hussain: running away doesnt work, the beam follows you
    for (int i = 0; i < 900 && game.getState() == GameState::Playing; ++i) game.update(1.f / 60, false, true, false);
    check(game.getState() == GameState::Dead, "boss beam follows a player who ignores the shield");
    for (int i = 0; i < 60 && game.getState() == GameState::Dead; ++i) game.update(1.f / 60, false, false, false);
    check(game.getState() == GameState::Playing && game.getBossPhase() == BossPhase::Beams,
          "dying in the final chapter restarts it automatically");
    // drag the taunt box over your head every frame, like a player holding it there
    const string openingTaunt = game.getTauntMessage();
    bool pausedMidFight = false;
    for (int i = 0; i < 2400 && game.getState() == GameState::Playing
         && game.getBossPhase() == BossPhase::Beams; ++i) {
        const sf::FloatRect p = game.getPlayerBounds();
        const sf::FloatRect box = game.getTauntBounds();
        game.mousePressed(sf::Vector2f(box.left + 20.f, box.top + 20.f));
        game.mouseMoved(sf::Vector2f(p.left + p.width * 0.5f - TauntBox::WIDTH * 0.5f + 20.f, p.top - 80.f + 20.f));
        if (i == 300) snapshot(game, target, "boss_shield");
        game.update(1.f / 60, false, false, false);
        if (i == 400 && !pausedMidFight) {
            game.pause();
            checkFrozenScreen(game, target);
            game.resume();
            pausedMidFight = true;
        }
    }
    game.mouseReleased();
    check(game.getState() == GameState::Playing && game.getBossPhase() == BossPhase::Glitch,
          "holding the taunt box overhead blocks every beam until the build glitches");
    check(game.getTauntMessage() != openingTaunt, "blocked beams change the developer's mood");
    for (int i = 0; i < 100; ++i) game.update(1.f / 60, false, false, false);
    snapshot(game, target, "boss_glitch");
    for (int i = 0; i < 300 && game.getBossPhase() == BossPhase::Glitch; ++i) game.update(1.f / 60, false, false, false);
    check(game.getBossPhase() == BossPhase::Fight, "glitch hands over to the developer fight");
    for (int i = 0; i < 70; ++i) game.update(1.f / 60, false, false, false);
    snapshot(game, target, "boss_fight");
    // the stomp itself is checked in checkLaterWorld, the result screen uses the normal win hook
    game.win();
    check(game.getState() == GameState::Victory, "beating the developer ends the game");
    snapshot(game, target, "boss_real_victory");
    ProgressSave reloaded;
    check(reloaded.load(save) && reloaded.isCompleted(6), "actual boss defeat saves chapter six completion");
    check(game.getRunSummary().getChaptersCleared() == 3, "later chapter run counts three actual clears");
    game.handleKey(sf::Keyboard::Enter);
    check(game.getState() == GameState::Credits, "real boss victory leads to credits");
    remove(save);
}

void checkLaterWorld() {
    Level level;
    Player player(Position(600, 444));
    DeveloperDirector dev;
    PatchManager patches;
    LevelBuilder::fillChapter(level, 4);
    for (int i = 0; i < 60; ++i) {
        player.handleInput(false, true, false);
        level.update(1.f / 60, player, dev, patches);
    }
    check(player.getBounds().left + player.getBounds().width <= 650.f, "closed ghost door blocks horizontal movement");
    level.setInteractionBounds(true, sf::FloatRect(230, 444, 28, 36), false, sf::FloatRect());
    level.update(1.f / 60, player, dev, patches);
    check(level.isGhostDoorOpen(), "ghost bounds open the linked door");
    level.setInteractionBounds(false, sf::FloatRect(), false, sf::FloatRect());
    level.update(1.f / 60, player, dev, patches);
    check(!level.isGhostDoorOpen(), "door closes when helper leaves");
    level.resetTraps();
    check(!level.isGhostDoorOpen(), "retry closes ghost door");
    player.respawn(Position(370, 376));
    level.update(1.f / 60, player, dev, patches);
    check(player.isOnGround() && player.getPosition().getY() == 376.f, "player lands on moving platform");
    const float carriedFrom = player.getPosition().getX();
    for (int i = 0; i < 20; ++i) level.update(1.f / 60, player, dev, patches);
    check(player.isOnGround() && player.getPosition().getX() > carriedFrom + 5.f, "moving platform carries its rider");

    LevelBuilder::fillChapter(level, 5);
    player.respawn(Position(400, 444));
    for (int i = 0; i < 100 && player.isAlive(); ++i) level.update(0.01f, player, dev, patches);
    check(!player.isAlive(), "chapter five gap kills without a popup bridge");
    patches.clearAll(player, level);
    LevelBuilder::fillChapter(level, 6);
    player.respawn(Position(200, 444));
    for (int i = 0; i < 240 && player.isAlive(); ++i) level.update(1.f / 60, player, dev, patches);
    check(!player.isAlive(), "boss beam hits a player without the shield");
    level.resetTraps();
    check(level.getBoss().getPhase() == BossPhase::Beams && !level.getBoss().isDefeated(),
          "retry resets the entire boss fight");
    patches.clearAll(player, level);

    // hussain: run away from each beam, the first 4 can be dodged, then it locks on
    player.respawn(Position(480, 444));
    int dir = 0;
    for (int i = 0; i < 1200 && player.isAlive() && level.getBoss().getStrikes() < 4; ++i) {
        dodgeStep(level, player, dir);
        level.update(1.f / 60, player, dev, patches);
    }
    check(player.isAlive() && level.getBoss().getStrikes() == 4, "the first four beam strikes can be dodged");
    for (int i = 0; i < 1200 && player.isAlive() && level.getBoss().getStrikes() < 7; ++i) {
        dodgeStep(level, player, dir);
        level.update(1.f / 60, player, dev, patches);
    }
    check(!player.isAlive(), "after four strikes the beam tracks you and running stops working");
    level.resetTraps();
    patches.clearAll(player, level);

    // hussain: shield held over the head, beams stop at the box
    player.respawn(Position(200, 444));
    for (int i = 0; i < 2400 && player.isAlive() && level.getBoss().getPhase() == BossPhase::Beams; ++i) {
        const sf::FloatRect p = player.getBounds();
        level.setShield(true, sf::FloatRect(p.left - 200.f, p.top - 90.f, 460.f, 54.f));
        level.update(1.f / 60, player, dev, patches);
    }
    check(player.isAlive() && level.getBoss().getPhase() == BossPhase::Glitch && level.getBoss().getBlocks() >= 5,
          "taunt box shield blocks every beam until the build glitches");
    level.setShield(false, sf::FloatRect());
    for (int i = 0; i < 300 && level.getBoss().getPhase() == BossPhase::Glitch; ++i)
        level.update(1.f / 60, player, dev, patches);
    check(level.getBoss().getPhase() == BossPhase::Fight, "glitch hands over to the developer fight");
    level.update(1.f / 60, player, dev, patches);
    check(player.getPosition().getY() == 444.f, "only the floor is left after the glitch");

    // drop straight onto his head
    const sf::FloatRect devBox = level.getBoss().getDevBounds();
    player.respawn(Position(devBox.left + 14.f, 340.f));
    LevelEvent seen = LevelEvent::None;
    for (int i = 0; i < 400 && seen != LevelEvent::BossWin && player.isAlive(); ++i) {
        level.update(1.f / 60, player, dev, patches);
        const LevelEvent e = level.takeEvent();
        if (e != LevelEvent::None) seen = e;
    }
    check(seen == LevelEvent::BossWin && player.isAlive(), "stomping the developer's head wins the game");
    check(player.getPosition().getY() > 600.f, "win only comes once the player has fallen off the screen");
    level.resetTraps();
    check(level.getBoss().getPhase() == BossPhase::Beams, "restart puts the boss back to the beams");

    // standing still in the fight, his code gets you
    DeveloperBoss boss;
    player.respawn(Position(100, 444));
    for (int i = 0; i < 2400 && boss.getPhase() != BossPhase::Fight; ++i) {
        const sf::FloatRect p = player.getBounds();
        boss.update(1.f / 60, player, true, sf::FloatRect(p.left - 200.f, p.top - 90.f, 460.f, 54.f));
    }
    bool labelled = false;
    for (int i = 0; i < 600 && player.isAlive(); ++i) {
        boss.update(1.f / 60, player);
        for (int s = 0; s < DeveloperBoss::MAX_SHOTS; ++s)
            if (boss.isShotActive(s) && boss.getShotText(s)[0] != '\0') labelled = true;
    }
    check(!player.isAlive() && labelled, "developer throws labelled code that kills a player who never jumps");
}
