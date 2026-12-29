#pragma once
#include <stdint.h>

namespace gd {
constexpr int Count = 10, Skins = 6, Width = 240, Height = 135;
constexpr int Rate = 240, SoundRate = 16000;

struct Object {
    int16_t x, y;
    uint8_t id, flags;  // clockwise quarter-turns, flip X/Y, coin index
};
struct Tint {
    int16_t x, ticks;
    uint32_t rgb;
};
struct Level {
    const char* name;
    const Object* objects;
    const Tint *sky, *ground;
    int size, skySize, groundSize, finish, difficulty, stars;
};
struct Sprite {
    uint32_t offset;  // ARGB4444
    int w, h;
};
struct AudioClip {
    uint32_t offset;
    int length;
};
extern Level levels[Count];
extern const float jumpSpeed, gravity, baseSpeed;
extern const Sprite scenery[143], names[Count], faces[5], skins[Skins];
extern const Sprite logo, play, arrow, star, emptyCoin, coin, rocket, ball;
extern const Sprite attempt, paused, complete, practice, restart, home, resume, checkpoint;
extern const Sprite numbers[11], soundOn, soundOff;

extern const uint8_t skyPatterns[],groundTile[48*48];
extern const uint16_t skyIndex[];
const uint16_t* spritePixels(const Sprite& s);
bool loadStage(int n);
void menuCache();
bool readEffect(int8_t* buffer, uint32_t offset, int count);
bool assetError();

enum Effect { Silent, Crash, Pickup, Finish, Click };
extern const AudioClip effects[5];
}
