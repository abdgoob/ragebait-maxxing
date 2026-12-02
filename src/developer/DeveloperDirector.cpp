#include "developer/DeveloperDirector.h"
#include "patches/ControlPatch.h"
#include "patches/GravityPatch.h"
#include "patches/PatchManager.h"
#include "stubs/Level.h"
#include "stubs/Player.h"

using namespace std;

DeveloperDirector::DeveloperDirector() : mood_(3), deathsThisLevel_(0), patchHappy_(false) {
    genericTaunts_[0] = "you died to a rectangle. sit with that.";
    genericTaunts_[1] = "i didnt even try that time. you just folded.";
    genericTaunts_[2] = "muscle memory? cute. i own that too.";
    genericTaunts_[3] = "logged. tagged. mocked. shipped.";
    genericTaunts_[4] = "you hesitated. thats why youre dead.";
    genericTaunts_[5] = "confidence is a bug. i patched it.";
    genericTaunts_[6] = "the floor filed a restraining order.";
    genericTaunts_[7] = "if this was luck based youd still lose.";
    genericTaunts_[8] = "retrying the same mistake is a personality.";
    genericTaunts_[9] = "your funeral, my telemetry.";
    genericTaunts_[10] = "skill issue, but like, medically.";
    genericTaunts_[11] = "we do not offer refunds. or dignity.";
}

void DeveloperDirector::setPatchHappy(bool on) { patchHappy_ = on; }

void DeveloperDirector::onPlayerDeath(Player& player, const Trap* trap) {
    (void)player;
    ++deathsThisLevel_;
    adjustMood(true);

    // hussain: a new line on every death, never the same one twice in a row
    string next = trap ? pickTaunt(trap->getKind()) : genericTaunts_[deathsThisLevel_ % TAUNT_COUNT];
    if (next == lastTaunt_) next = genericTaunts_[(deathsThisLevel_ + 5) % TAUNT_COUNT];
    lastTaunt_ = next;
}

void DeveloperDirector::onLevelStart(const Level& level) {
    deathsThisLevel_ = 0;
    lastTaunt_ = "welcome to " + level.getName() + ". i already know how you die.";
    if (level.getName() == "04 unpaid intern") lastTaunt_ = "need help? record yourself on the plate, then retry. unpaid of course.";
    if (level.getName() == "05 accept all cookies") lastTaunt_ = "press each x twice. one popup is load bearing. which one? thats the fun part.";
    if (level.getName() == "06 the final hotfix") lastTaunt_ = "my beam follows you. running wont help. nothing will.";
    mood_ = 3;
}

void DeveloperDirector::onRetry(Player& player) {
    player.respawn();
    const char* retries[4] = {
        "same route. same funeral. love the consistency.",
        "respawned so i can watch it again in 4k.",
        "the floor asked for a rematch. i said yes for you.",
        "bold of you to come back like you learned something."
    };
    lastTaunt_ = retries[deathsThisLevel_ % 4];
}

void DeveloperDirector::onFakeCheckpoint() {
    lastTaunt_ = "progress saved*  *in a text file i deleted. skill issue.";
}

void DeveloperDirector::onFakeExit(int chapter) {
    if (chapter == 1) lastTaunt_ = "aww you thought that door was real. floor expires. real exit is further right.";
    else if (chapter == 2) lastTaunt_ = "wrong door, tourist. spikes warming up. back up then take the far one.";
    else if (chapter == 3) lastTaunt_ = "victory rolled back. left is right now. thanks for the free qa.";
    else if (chapter == 4) lastTaunt_ = "your ghost did the work. i moved the exit because i felt like it.";
    else lastTaunt_ = "cookies accepted. your data, my door. actual exit is further right.";
    mood_ = 5;
}

string DeveloperDirector::getLastTaunt() const { return lastTaunt_; }

string DeveloperDirector::getLastPatchReason() const { return lastPatchReason_; }

int DeveloperDirector::getMood() const { return mood_; }

void DeveloperDirector::maybeDropPatch(Player& player, Level& level, PatchManager& pm) {
    (void)player;
    (void)level;

    int every = patchHappy_ ? 1 : 2;
    if (deathsThisLevel_ > 0 && deathsThisLevel_ % every == 0 && !pm.hasPending()) {
        if (deathsThisLevel_ % 4 == 0) {
            lastPatchReason_ = "you keep dying so im changing gravity. cope.";
            pm.queuePatch(new GravityPatch(1300.f));
        } else {
            lastPatchReason_ = "controls felt too intuitive. i fixed that.";
            pm.queuePatch(new ControlPatch());
        }
    }
}

string DeveloperDirector::pickTaunt(TrapKind kind) const {
    if (kind == TrapKind::Spike) {
        const char* lines[3] = {
            "spikes waited until you felt clever. then they ate you.",
            "you jumped INTO them. i almost respect the commitment.",
            "the spikes didnt move. your ego did."
        };
        return lines[deathsThisLevel_ % 3];
    }
    if (kind == TrapKind::FakePlatform) {
        const char* lines[3] = {
            "that floor was a lie with extra steps. you bought it.",
            "solid looking. load bearing. gone. you.",
            "you stood on a punchline. thats on you."
        };
        return lines[deathsThisLevel_ % 3];
    }
    if (kind == TrapKind::ControlSwap) {
        const char* lines[3] = {
            "left is right. your brain is still buffering.",
            "keyboard works. you dont.",
            "you walked yourself into traffic. artistic."
        };
        return lines[deathsThisLevel_ % 3];
    }
    if (kind == TrapKind::Boulder) {
        const char* lines[4] = {
            "a rock. you lost a race to a rock.",
            "the boulder had one job and it did it.",
            "rolling at 100 pixels a second. you at zero.",
            "you heard it coming and still stood there."
        };
        return lines[deathsThisLevel_ % 4];
    }
    return genericTaunts_[deathsThisLevel_ % TAUNT_COUNT];
}

void DeveloperDirector::adjustMood(bool playerDied) {
    if (playerDied && mood_ < 5) ++mood_;
    if (!playerDied && mood_ > 1) --mood_;
}
