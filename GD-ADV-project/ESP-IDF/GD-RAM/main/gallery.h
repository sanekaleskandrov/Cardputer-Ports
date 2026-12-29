#pragma once
#include "data.h"

namespace gd::ui {
constexpr int Categories=11, Paints=107, PerPage=36;
enum Category { CubeArt, ShipArt, BallArt, UFO, Wave, Robot, Spider, Swing, Jetpack, Trail, Explosion };
struct Picture { uint32_t offset:20, w:6, h:6; };
extern const uint32_t paint[Paints], masks[256];
extern const uint16_t sizes[Categories], starts[Categories];
extern const Picture pictures[], bursts[19][6];
#ifdef GD_SD_GARAGE
bool loadGallery();
const uint8_t* readMask(const Picture& pic);
#else
extern const uint8_t pixels[];
inline const uint8_t* readMask(const Picture& pic) { return pixels+pic.offset; }
#endif
extern const Sprite mainIcons[10], social[6], tiles[15], tabs[22], settingsText[7];
extern const Sprite fire[6], flames[36], resources[7], streaks[7], panelArt[2];
extern const Sprite profileBtn, moreGames, info, selectIcon, tabLine, nextPage, side;
extern const Sprite back, corner, door, unlocked, shop, brush, drops, navOn, navOff;
extern const Sprite top, foot, button, smallButton, checkYes, checkNo, cog, chain, slider;
extern const Sprite settings, music, sfx, menu, normal, practiceMode, garageTitle, profileTitle;
extern const Sprite titles[11], normalText[10], tinyLogo, editorTitle, letter[36], flare;
inline int pages(int group) { return (sizes[group]+PerPage-1)/PerPage; }
}

static_assert(sizeof(gd::ui::Picture)==4);
