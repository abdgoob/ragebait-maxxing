#include "levels/LevelBuilder.h"
#include "traps/TrapFactory.h"
#include "world/Platform.h"

using namespace std;

// ground top 480, spikes sit at 456 so teeth rest on the floor
const float kSpikeY = 456.f;
const float kPadY = 464.f;
const float kFakeY = 480.f; // lid sits on the pit, same top as the real ground

const char* LevelBuilder::chapterName(int chapter) {
    if (chapter == 1) return "01 everything is fine";
    if (chapter == 2) return "02 skill issue";
    if (chapter == 3) return "03 patch hell";
    if (chapter == 4) return "04 unpaid intern";
    if (chapter == 5) return "05 accept all cookies";
    if (chapter == 6) return "06 the final hotfix";
    return "test pit";
}

const char* LevelBuilder::environmentName(int chapter) {
    if (chapter == 1) return "the false garden";
    if (chapter == 2) return "the foundry";
    if (chapter == 3) return "corrupted servers";
    if (chapter == 4) return "automation plant";
    if (chapter == 5) return "broken desktop";
    if (chapter == 6) return "system core";
    return "test pit";
}

void addLedge(Level& level, float x, float y, float w, sf::Color color) {
    Platform* ledge = new Platform(Position(x, y), w, 14.f);
    ledge->setJumpThrough(true);
    ledge->setColor(color);
    level.addPlatform(ledge);
}

void addChapterLedges(Level& level, int chapter) {
    // extra vertical routes, original floor traps stay where they are
    if (chapter == 1) {
        addLedge(level, 150.f, 378.f, 90.f, sf::Color(70, 130, 70));
        addLedge(level, 330.f, 348.f, 100.f, sf::Color(70, 130, 70));
        addLedge(level, 620.f, 368.f, 88.f, sf::Color(70, 130, 70));
    } else if (chapter == 2) {
        addLedge(level, 90.f, 372.f, 110.f, sf::Color(120, 80, 60));
        addLedge(level, 480.f, 350.f, 100.f, sf::Color(120, 80, 60));
        addLedge(level, 720.f, 378.f, 90.f, sf::Color(120, 80, 60));
    } else if (chapter == 3) {
        addLedge(level, 80.f, 360.f, 90.f, sf::Color(80, 70, 130));
        addLedge(level, 390.f, 338.f, 80.f, sf::Color(80, 70, 130));
        addLedge(level, 660.f, 358.f, 90.f, sf::Color(80, 70, 130));
    } else if (chapter == 4) {
        addLedge(level, 40.f, 378.f, 80.f, sf::Color(70, 110, 110));
        addLedge(level, 760.f, 360.f, 90.f, sf::Color(70, 110, 110));
    } else if (chapter == 5) {
        // bank on the start side only so the popup is still the pit bridge
        addLedge(level, 40.f, 368.f, 110.f, sf::Color(90, 140, 190));
    } else if (chapter == 6) {
        addLedge(level, 40.f, 378.f, 120.f, sf::Color(50, 90, 140));
        addLedge(level, 780.f, 378.f, 120.f, sf::Color(50, 90, 140));
    }
}

void LevelBuilder::fillChapter(Level& level, int chapter) {
    level.clearTraps();
    level.setPit(0.f, 0.f);
    level.setName(chapterName(chapter));

    if (chapter == 2) chapterTwo(level);
    else if (chapter == 3) chapterThree(level);
    else if (chapter == 1) chapterOne(level);
    else if (chapter == 4) {
        level.addTrap(TrapFactory::makeSpike(Position(470.f, kSpikeY), 35.f, 2.8f));
        level.addTrap(TrapFactory::makeHiddenSpike(Position(545.f, kSpikeY), 50.f, 0.34f));
        // hussain: boulder hangs right over the fake exit and drops 0.2s after you get there
        level.addTrap(TrapFactory::makeBoulder(801.f, 0.2f, 100.f, 220.f, 1000.f, 785.f, true));
    } else if (chapter == 5) {
        level.setPit(340.f, 700.f);
        level.addTrap(TrapFactory::makeHiddenSpike(Position(318.f, kSpikeY), 38.f, 0.3f));
        level.addTrap(TrapFactory::makeSpike(Position(750.f, kSpikeY), 12.f, 2.2f));
        // hussain: boulder drops behind the spawn and chases you to the pit, figure out the popup fast
        level.addTrap(TrapFactory::makeBoulder(4.f, 3.4f, 45.f, 100.f, 340.f));
    }
    level.setupTrolls(chapter);
    addChapterLedges(level, chapter);
}

void LevelBuilder::chapterOne(Level& level) {
    // innocent seam, then the first disguised pit — level devil style bait
    level.setPit(300.f, 430.f);
    level.addTrap(TrapFactory::makeSneakyFloor(Position(300.f, kFakeY), 130.f, 24.f, 0.22f));
    level.addTrap(TrapFactory::makeSpike(Position(490.f, kSpikeY), 0.f, 0.f));
    level.addTrap(TrapFactory::makeSpike(Position(700.f, kSpikeY), 50.f, 2.8f));
}

void LevelBuilder::chapterTwo(Level& level) {
    level.addTrap(TrapFactory::makeSpike(Position(220.f, kSpikeY), 60.f, 3.3f));
    level.setPit(430.f, 560.f);
    level.addTrap(TrapFactory::makeFakeFloor(Position(425.f, kFakeY), 140.f, 24.f));
    level.addTrap(TrapFactory::makeCtrlPad(Position(620.f, kPadY)));
    level.addTrap(TrapFactory::makeSpike(Position(760.f, kSpikeY), 35.f, 4.f));
}

void LevelBuilder::chapterThree(Level& level) {
    level.addTrap(TrapFactory::makeSpike(Position(180.f, kSpikeY), 65.f, 4.f));
    level.addTrap(TrapFactory::makeCtrlPad(Position(340.f, kPadY)));
    level.setPit(500.f, 610.f);
    level.addTrap(TrapFactory::makeFakeFloor(Position(495.f, kFakeY), 120.f, 24.f));
    level.addTrap(TrapFactory::makeSpike(Position(720.f, kSpikeY), 50.f, 4.6f));
}