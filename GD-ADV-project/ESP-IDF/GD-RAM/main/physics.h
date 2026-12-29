#pragma once
#include "data.h"

namespace gd {
// In garage order. The first three modes are used in the ten official levels.
enum Mode : uint8_t { Cube, Ship, Ball, Saucer, Wave, Robot, Spider, Swing, Jetpack };
inline bool freeRun(Mode m) { return m==Cube || m==Robot; }
inline bool flying(Mode m) { return m==Ship || m==Jetpack; }
enum Result : uint8_t { Running, Dead, Won };

struct Player {
    float x=15, y=15, vy=0, angle=0, bottom=0;
    int tick=0, near=0, lastPad=-1, lastOrb=-1, lastPortal=-1;
    Mode mode=Cube;
    uint8_t coins=0, buffer=0, grace=0, thrust=0;
    bool grounded=true, inverted=false, mirrored=false, held=false;
    int ceiling() const { return (int)bottom + (mode==Ball ? 240 : 300); }
    int percent(const Level& level) const;
    Result step(const Level& level, bool down);
};
inline float absolute(float f) { return f < 0 ? -f : f; }
inline float bound(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline bool isPortal(int id) { return (id>=10 && id<=13) || (id>=45 && id<=47); }
inline bool isOrb(int id) { return id==36 || id==84 || id==141; }
inline bool isPad(int id) { return id==35 || id==67 || id==140; }
inline bool isSolid(int id) {
    return (id<=7 && id!=5) || id==40 || (id>=62 && id<=75 && id!=67 && id!=73) || id==83;
}
}
