#include "traps/TrapFactory.h"
#include "traps/BoulderTrap.h"
#include "traps/ControlTrap.h"
#include "traps/FakePlatform.h"
#include "traps/SpikeTrap.h"

using namespace std;

Trap* TrapFactory::create(TrapKind kind, const Position& pos) {
    if (kind == TrapKind::Spike) return makeSpike(pos, 70.f, 3.f);
    if (kind == TrapKind::FakePlatform) return makeFakeFloor(pos, 110.f, 24.f);
    if (kind == TrapKind::ControlSwap) return makeCtrlPad(pos);
    return makeSpike(pos, 50.f, 2.f);
}

Trap* TrapFactory::createFromTag(const string& tag, const Position& pos) {
    if (tag == "spike") return create(TrapKind::Spike, pos);
    if (tag == "fake_floor" || tag == "fake") return create(TrapKind::FakePlatform, pos);
    if (tag == "ctrl" || tag == "control") return create(TrapKind::ControlSwap, pos);
    return create(TrapKind::Spike, pos);
}

Trap* TrapFactory::makeSpike(const Position& pos, float moveDist, float speed) {
    return new SpikeTrap(pos, moveDist, speed);
}

Trap* TrapFactory::makeHiddenSpike(const Position& pos, float popRange, float popDelay) {
    return new SpikeTrap(pos, 0.f, 0.f, popRange, popDelay);
}

Trap* TrapFactory::makeFakeFloor(const Position& pos, float w, float h) {
    return new FakePlatform(pos, w, h);
}

Trap* TrapFactory::makeSneakyFloor(const Position& pos, float w, float h, float holdDelay) {
    return new FakePlatform(pos, w, h, holdDelay, false);
}

Trap* TrapFactory::makeLateFloor(const Position& pos, float w, float h) {
    return new FakePlatform(pos, w, h, 0.f, true);
}

Trap* TrapFactory::makeCtrlPad(const Position& pos) {
    return new ControlTrap(pos, 44.f, 16.f);
}

Trap* TrapFactory::makeBoulder(float dropX, float dropDelay, float startSpeed, float maxSpeed, float stopX,
                               float triggerX, bool showWhileWaiting) {
    return new BoulderTrap(dropX, dropDelay, startSpeed, maxSpeed, stopX, triggerX, showWhileWaiting);
}