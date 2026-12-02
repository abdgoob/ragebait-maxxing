#pragma once

#include "traps/Trap.h"
#include <string>

using namespace std;

// factory bc proposal said so and its easier than new everywhere

class TrapFactory {
public:
    static Trap* create(TrapKind kind, const Position& pos);
    static Trap* createFromTag(const string& tag, const Position& pos);
    static Trap* makeSpike(const Position& pos, float moveDist, float speed);
    static Trap* makeHiddenSpike(const Position& pos, float popRange, float popDelay);
    static Trap* makeFakeFloor(const Position& pos, float w, float h);
    static Trap* makeSneakyFloor(const Position& pos, float w, float h, float holdDelay);
    static Trap* makeLateFloor(const Position& pos, float w, float h);
    static Trap* makeCtrlPad(const Position& pos);
    // hussain: rolling boulder, triggerX below 0 starts the countdown right away
    static Trap* makeBoulder(float dropX, float dropDelay, float startSpeed, float maxSpeed, float stopX,
                             float triggerX = -1.f, bool showWhileWaiting = false);
};