#pragma once
#include "game.h"
#include <stdio.h>

namespace gd {
// Caller owns the filesystem. Saves alternate between two files to survive power loss.
bool restore(Profile& p);
bool persist(Profile p);
bool hasMusic(int index);
class Mixer {
    FILE* song=nullptr;
    int current=-2, position=0, fxId=0, fxCursor=0;
    AudioClip clip{};
    void startTrack(int track);
public:
    static constexpr int Block=256;
    void render(const AudioState& state, int16_t* stereo, bool sd);
    ~Mixer() { if (song) fclose(song); }
};
}
