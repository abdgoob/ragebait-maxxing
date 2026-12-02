#include "developer/DeveloperDirector.h"
#include "game/AttemptRecorder.h"
#include "levels/LevelBuilder.h"
#include "patches/PatchManager.h"
#include "stubs/Level.h"
#include "stubs/Player.h"
#include "traps/BoulderTrap.h"
#include "traps/TrapFactory.h"
#include "world/Door.h"
#include "world/MovingPlatform.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace std;

// hussain's movement and world checks, runs the real level code frame by frame

const float kFrame = 1.f / 60.f;
int passed = 0;

void check(bool ok, const char* message) {
    if (!ok) {
        cerr << "failed: " << message << "\n";
        exit(1);
    }
    ++passed;
}

bool near(float a, float b) { return fabs(a - b) < 0.6f; }

// runs a few frames and remembers the last interesting level event
LevelEvent step(Level& level, Player& player, int frames, bool left, bool right, bool jump) {
    DeveloperDirector dev;
    PatchManager patches;
    LevelEvent seen = LevelEvent::None;
    for (int i = 0; i < frames; ++i) {
        player.handleInput(left, right, jump);
        level.update(kFrame, player, dev, patches);
        const LevelEvent event = level.takeEvent();
        if (event != LevelEvent::None) seen = event;
    }
    patches.clearAll(player, level);
    return seen;
}

void checkPosition() {
    const Position a(3.f, 4.f);
    const Position b(1.f, 2.f);
    check(a + b == Position(4.f, 6.f), "positions add");
    check(a - b == Position(2.f, 2.f), "positions subtract");
    check(a * 2.f == Position(6.f, 8.f), "positions scale");
    Position c = a;
    c += b;
    check(c == Position(4.f, 6.f) && c != a, "plus equals changes the left side");
    check(Position(1.f, 1.f) == Position(1.0004f, 1.f), "tiny float differences still count as equal");
}

void checkPlayer() {
    Level level;
    Player player(Position(100.f, 444.f));
    step(level, player, 30, false, false, false);
    check(near(player.getPosition().getY(), 444.f) && player.isOnGround(), "player rests on the ground");

    step(level, player, 5, false, true, false);
    check(player.getVelocity().getX() > 0.f && player.getVelocity().getX() < 220.f, "player speeds up instead of snapping");
    step(level, player, 60, false, true, false);
    check(near(player.getVelocity().getX(), 220.f), "player reaches top speed");
    step(level, player, 60, false, false, false);
    check(near(player.getVelocity().getX(), 0.f), "friction stops the player");

    // full jump against a quick tap
    Player high(Position(300.f, 444.f));
    Player low(Position(300.f, 444.f));
    step(level, high, 2, false, false, false);
    step(level, low, 2, false, false, false);
    float highTop = 1000.f;
    float lowTop = 1000.f;
    for (int i = 0; i < 60; ++i) {
        step(level, high, 1, false, false, true);
        step(level, low, 1, false, false, i < 3);
        if (high.getPosition().getY() < highTop) highTop = high.getPosition().getY();
        if (low.getPosition().getY() < lowTop) lowTop = low.getPosition().getY();
    }
    check(highTop < 380.f, "holding jump goes high");
    check(lowTop > highTop + 20.f, "letting go early cuts the jump short");

    player.setControlsFlipped(true);
    step(level, player, 20, false, true, false);
    check(player.getVelocity().getX() < 0.f, "flipped controls send right to the left");
    player.setControlsFlipped(false);

    const int deaths = player.getDeathCount();
    player.kill();
    check(!player.isAlive() && player.getDeathCount() == deaths + 1, "kill counts a death");
    player.respawn(Position(200.f, 444.f));
    check(player.isAlive() && player.getSpawnPoint() == Position(200.f, 444.f), "respawn brings you back at the spawn");
}

void checkCoyoteAndBuffer() {
    // walk off a floating ledge and press jump a moment later, still jumps
    Level level;
    level.addPlatform(new Platform(0.f, 300.f, 200.f, 20.f));
    Player player(Position(150.f, 264.f));
    step(level, player, 5, false, false, false);
    bool leftEdge = false;
    for (int i = 0; i < 60 && !leftEdge; ++i) {
        step(level, player, 1, false, true, false);
        leftEdge = !player.isOnGround();
    }
    step(level, player, 2, false, true, false);
    step(level, player, 1, false, true, true);
    check(player.getVelocity().getY() < 0.f, "coyote time lets you jump just after the ledge");

    // press jump just before landing, jump happens on touchdown
    Level flat;
    Player faller(Position(100.f, 380.f));
    bool pressed = false;
    bool jumped = false;
    for (int i = 0; i < 120 && !jumped; ++i) {
        const bool closeToGround = faller.getPosition().getY() > 425.f;
        step(flat, faller, 1, false, false, closeToGround && !pressed);
        if (closeToGround) pressed = true;
        if (pressed && faller.getVelocity().getY() < -100.f) jumped = true;
    }
    check(jumped, "jump pressed just before landing still happens");

    Player gone(Position(100.f, 444.f));
    gone.setPosition(100.f, 600.f);
    gone.update(kFrame);
    check(!gone.isAlive(), "falling off the bottom kills you");
}

void checkCollision() {
    Level level;
    level.addPlatform(new Platform(300.f, 400.f, 40.f, 80.f));
    Player player(Position(200.f, 444.f));
    step(level, player, 120, false, true, false);
    check(near(player.getPosition().getX(), 272.f), "wall stops you at its left side");
    check(player.isAlive() && player.isOnGround(), "walking into a wall keeps you on the ground");

    Player other(Position(420.f, 444.f));
    step(level, other, 120, true, false, false);
    check(near(other.getPosition().getX(), 340.f), "wall stops you at its right side");

    Level roof;
    roof.addPlatform(new Platform(60.f, 380.f, 120.f, 20.f));
    Player jumper(Position(100.f, 444.f));
    step(roof, jumper, 2, false, false, false);
    float highest = 1000.f;
    for (int i = 0; i < 60; ++i) {
        step(roof, jumper, 1, false, false, i < 30);
        if (jumper.getPosition().getY() < highest) highest = jumper.getPosition().getY();
    }
    check(highest < 420.f, "you actually jumped up to the ceiling");
    check(highest >= 399.9f, "ceiling stops your head going through");
    step(roof, jumper, 60, false, false, false);
    check(near(jumper.getPosition().getY(), 444.f), "you fall back down after bumping your head");

    Level edges;
    Player walker(Position(40.f, 444.f));
    step(edges, walker, 90, true, false, false);
    check(walker.isAlive() && near(walker.getPosition().getX(), 0.f), "left screen edge holds you in");
    walker.respawn(Position(900.f, 444.f));
    step(edges, walker, 90, false, true, false);
    check(walker.isAlive() && near(walker.getPosition().getX(), 932.f), "right screen edge holds you in");
}

void checkPlatforms() {
    Level level;
    Platform* shelf = new Platform(500.f, 350.f, 100.f, 20.f);
    level.addPlatform(shelf);
    Player player(Position(520.f, 200.f));
    step(level, player, 120, false, false, false);
    check(near(player.getPosition().getY(), 314.f) && player.isOnGround(), "you land on a floating platform");

    shelf->setEnabled(false);
    step(level, player, 120, false, false, false);
    check(near(player.getPosition().getY(), 444.f), "switched off platforms let you fall through");

    Level ride;
    MovingPlatform* lift = new MovingPlatform(Position(100.f, 400.f), 100.f, 20.f, Position(200.f, 0.f), 100.f);
    ride.addPlatform(lift);
    Player rider(Position(120.f, 340.f));
    step(ride, rider, 30, false, false, false);
    const float gapBefore = rider.getPosition().getX() - lift->getPosition().getX();
    step(ride, rider, 60, false, false, false);
    const float gapAfter = rider.getPosition().getX() - lift->getPosition().getX();
    check(lift->getPosition().getX() > 150.f, "moving platform actually moves");
    check(near(gapBefore, gapAfter), "moving platform carries the player along");
    check(near(rider.getPosition().getY(), 364.f), "rider stays on top of the moving platform");

    ride.resetTraps();
    check(near(lift->getPosition().getX(), 100.f), "retry puts moving platforms back");
}

void checkSwitchAndDoor() {
    PressureSwitch plate(Position(100.f, 472.f));
    Door door(Position(300.f, 380.f), 20.f, 100.f, &plate);
    check(!door.isOpen() && door.isSolid(), "door starts closed and solid");
    plate.setPressed(true);
    door.update(kFrame);
    check(door.isOpen() && !door.isSolid(), "pressed plate opens the linked door");
    plate.setPressed(false);
    door.update(kFrame);
    check(!door.isOpen(), "door shuts when the plate is let go");
    check(plate.touches(sf::FloatRect(110.f, 444.f, 28.f, 36.f)), "a body standing on the plate touches it");
    check(!plate.touches(sf::FloatRect(300.f, 444.f, 28.f, 36.f)), "a body far away does not");

    // the real chapter 4 door, closed then held open by the ghost
    Level level;
    LevelBuilder::fillChapter(level, 4);
    Player player(Position(560.f, 444.f));
    step(level, player, 90, false, true, false);
    check(player.getBounds().left + player.getBounds().width <= 650.f, "closed chapter 4 door blocks you");
    level.setInteractionBounds(true, sf::FloatRect(230.f, 444.f, 28.f, 36.f), false, sf::FloatRect());
    step(level, player, 60, false, true, false);
    check(level.isGhostDoorOpen() && player.getPosition().getX() > 680.f, "ghost on the plate lets you through");
    level.setInteractionBounds(false, sf::FloatRect(), false, sf::FloatRect());
    step(level, player, 2, false, false, false);
    check(!level.isGhostDoorOpen(), "door shuts once the ghost is gone");

    // door slams while you stand inside it, you get pushed out
    Player stuck(Position(650.f, 444.f));
    level.setInteractionBounds(true, sf::FloatRect(230.f, 444.f, 28.f, 36.f), false, sf::FloatRect());
    step(level, stuck, 3, false, false, false);
    level.setInteractionBounds(false, sf::FloatRect(), false, sf::FloatRect());
    step(level, stuck, 3, false, false, false);
    check(!stuck.getBounds().intersects(sf::FloatRect(650.f, 170.f, 28.f, 310.f)), "closing door pushes you out");
}

void checkExitsAndCheckpoints() {
    Exit fake(Position(200.f, 416.f), 48.f, 64.f, true);
    Exit real(Position(400.f, 416.f), 48.f, 64.f);
    const sf::FloatRect atFake(210.f, 444.f, 28.f, 36.f);
    check(fake.isFake() && !real.isFake(), "exits know if they are fake");
    check(fake.isReachedBy(atFake), "walking into the fake exit reaches it");
    fake.use();
    check(!fake.isReachedBy(atFake), "fake exit vanishes after fooling you");
    fake.reset();
    check(fake.isReachedBy(atFake), "retry brings the fake exit back");
    real.use();
    check(real.isReachedBy(sf::FloatRect(410.f, 444.f, 28.f, 36.f)), "the real exit stays after use");
    real.setEnabled(false);
    check(!real.isReachedBy(sf::FloatRect(410.f, 444.f, 28.f, 36.f)), "a disabled exit cant be used");

    Checkpoint flag(Position(400.f, 424.f));
    check(near(flag.getFloorY(), 480.f), "checkpoint knows where the floor is");
    flag.markReached();
    check(flag.isReached(), "checkpoint remembers it was reached");
    flag.reset();
    check(!flag.isReached(), "checkpoint reset forgets");

    // chapter 3: real checkpoint, fake exit, then the real exit shows up
    Level level;
    LevelBuilder::fillChapter(level, 3);
    Player player(Position(650.f, 444.f));
    check(step(level, player, 1, false, false, false) == LevelEvent::Checkpoint, "real checkpoint saves");
    check(near(player.getSpawnPoint().getX(), 640.f) && near(player.getSpawnPoint().getY(), 444.f),
        "real checkpoint spawns you standing next to it");
    player.respawn(Position(815.f, 444.f));
    check(step(level, player, 1, false, false, false) == LevelEvent::FakeExit, "fake exit fools you first");
    // wait where the real exit will be, it only shows up a moment after the betrayal
    player.respawn(Position(915.f, 444.f));
    check(step(level, player, 10, false, false, false) == LevelEvent::None, "real exit is hidden at first");
    check(step(level, player, 40, false, false, false) == LevelEvent::RealExit, "real exit appears and finishes the chapter");

    // chapter 2: the fake checkpoint lies about saving
    Level two;
    LevelBuilder::fillChapter(two, 2);
    Player liar(Position(595.f, 444.f));
    check(step(two, liar, 1, false, false, false) == LevelEvent::FakeCheckpoint, "fake checkpoint says it saved");
    check(liar.getSpawnPoint() == Position(595.f, 444.f), "fake checkpoint does not move your spawn");
}

void checkFakeFloorAndPopup() {
    Level level;
    level.setPit(430.f, 560.f);
    level.addTrap(TrapFactory::makeFakeFloor(Position(425.f, 480.f), 140.f, 24.f));
    Player player(Position(300.f, 444.f));
    step(level, player, 240, false, true, false);
    check(!player.isAlive(), "fake floor over the pit drops you in");

    Level window;
    window.setInteractionBounds(false, sf::FloatRect(), true, sf::FloatRect(300.f, 300.f, 200.f, 120.f));
    Player faller(Position(350.f, 200.f));
    step(window, faller, 120, false, false, false);
    check(near(faller.getPosition().getY(), 264.f) && faller.isOnGround(), "dropped popup holds you up");
}

void checkGhost() {
    AttemptRecorder recorder;
    recorder.startAttempt(Position(80.f, 444.f));
    for (int i = 1; i <= 120; ++i) recorder.record(kFrame, Position(80.f + i, 444.f));
    recorder.finishAttempt();
    recorder.startAttempt(Position(80.f, 444.f));
    check(recorder.hasGhost(), "a finished attempt leaves a ghost");
    for (int i = 0; i < 60; ++i) recorder.updateReplay(kFrame);
    check(near(recorder.getGhostPosition().getX(), 140.f), "ghost is where you were at the same moment");
    for (int i = 0; i < 200; ++i) recorder.updateReplay(kFrame);
    check(near(recorder.getGhostPosition().getX(), 200.f), "ghost stays where your attempt ended");

    // a really long attempt that ends standing on the plate
    AttemptRecorder longRun;
    longRun.startAttempt(Position(80.f, 444.f));
    for (int i = 0; i < AttemptRecorder::MAX_FRAMES + 600; ++i) longRun.record(kFrame, Position(700.f, 444.f));
    longRun.record(kFrame, Position(230.f, 444.f));
    longRun.finishAttempt();
    longRun.startAttempt(Position(80.f, 444.f));
    for (int i = 0; i < AttemptRecorder::MAX_FRAMES + 700; ++i) longRun.updateReplay(kFrame);
    check(near(longRun.getGhostPosition().getX(), 230.f), "ghost of a long attempt still ends where you ended");

    // ghost box standing on the chapter 4 plate opens the door
    Level level;
    LevelBuilder::fillChapter(level, 4);
    Player player(Position(80.f, 444.f));
    const Position at = longRun.getGhostPosition();
    level.setInteractionBounds(true, sf::FloatRect(at.getX(), at.getY(), 28.f, 36.f), false, sf::FloatRect());
    step(level, player, 2, false, false, false);
    check(level.isGhostDoorOpen(), "replayed ghost on the plate holds the door open");
}

void checkBoulder() {
    // on its own: hangs at the top, drops, then rolls into whoever is standing there
    Level level;
    Trap* rock = TrapFactory::makeBoulder(4.f, 0.5f, 45.f, 100.f, 340.f);
    level.addTrap(rock);
    BoulderTrap* boulder = static_cast<BoulderTrap*>(rock);
    Player idle(Position(200.f, 444.f));
    step(level, idle, 20, false, false, false);
    check(idle.isAlive() && boulder->isWaiting(), "boulder waits at the top before it drops");
    step(level, idle, 360, false, false, false);
    check(!idle.isAlive(), "rolling boulder flattens a player who stands still");

    // rolls off the pit edge and is gone, a restart brings it back
    Level pit;
    pit.setPit(340.f, 700.f);
    Trap* rock2 = TrapFactory::makeBoulder(4.f, 0.2f, 45.f, 100.f, 340.f);
    pit.addTrap(rock2);
    BoulderTrap* faller = static_cast<BoulderTrap*>(rock2);
    Player away(Position(800.f, 444.f));
    step(pit, away, 600, false, false, false);
    check(faller->isGone() && !faller->isActive() && away.isAlive(), "boulder drops into the pit and stays gone");
    pit.resetTraps();
    check(faller->isWaiting() && faller->isActive(), "restart puts the boulder back at the top");

    // chapter 5: you get a few seconds to work out the popup bridge
    Level five;
    LevelBuilder::fillChapter(five, 5);
    Player slow(Position(80.f, 444.f));
    step(five, slow, 420, false, false, false);
    check(!slow.isAlive(), "chapter five boulder gets you if you never move");
    five.resetTraps();
    Player thinker(Position(80.f, 444.f));
    step(five, thinker, 180, false, false, false); // three seconds of figuring it out
    five.setInteractionBounds(false, sf::FloatRect(), true, sf::FloatRect(350.f, 420.f, 320.f, 12.f));
    LevelEvent seen = LevelEvent::None;
    bool jump = false;
    int jumps = 0;
    for (int i = 0; i < 600 && thinker.isAlive() && seen != LevelEvent::RealExit; ++i) {
        const sf::FloatRect box = thinker.getBounds();
        if (jumps == 0 && box.left > 270.f) { jump = true; ++jumps; }
        if (jumps == 1 && box.left > 470.f) jump = false;
        if (jumps == 1 && box.left > 650.f) { jump = true; ++jumps; }
        if (jumps == 2 && box.left > 810.f) jump = false;
        const LevelEvent e = step(five, thinker, 1, false, true, jump);
        if (e != LevelEvent::None) seen = e;
    }
    check(thinker.isAlive() && seen == LevelEvent::RealExit, "chapter five bridge still beats the boulder after a pause");

    // chapter 4: boulder hangs over the fake exit and drops 0.2s after you get there
    Level four;
    LevelBuilder::fillChapter(four, 4);
    Player early(Position(700.f, 444.f));
    step(four, early, 30, false, false, false);
    check(early.isAlive(), "chapter four boulder waits until you reach the fake exit");
    four.resetTraps();
    Player loiter(Position(810.f, 444.f));
    step(four, loiter, 120, false, false, false);
    check(!loiter.isAlive(), "standing on the chapter four fake exit gets you flattened");
    four.resetTraps();
    Player runner(Position(700.f, 444.f));
    LevelEvent last = LevelEvent::None;
    for (int i = 0; i < 300 && runner.isAlive() && last != LevelEvent::RealExit; ++i) {
        const LevelEvent e = step(four, runner, 1, false, true, false);
        if (e != LevelEvent::None) last = e;
    }
    check(runner.isAlive() && last == LevelEvent::RealExit, "running straight on in chapter four outruns the boulder");
}

int main() {
    checkPosition();
    checkPlayer();
    checkCoyoteAndBuffer();
    checkCollision();
    checkPlatforms();
    checkSwitchAndDoor();
    checkExitsAndCheckpoints();
    checkFakeFloorAndPopup();
    checkGhost();
    checkBoulder();
    cout << "world checks passed: " << passed << "\n";
    return 0;
}
