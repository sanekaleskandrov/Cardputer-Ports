#include "game.h"

namespace gd {
#include "generated/routes.inc"

void Game::select() {
    if (onlineMap) { custom=onlineMap=false;setScreen(Panel);page=Community;menuCache(); }
    else if (custom) { custom=false; setScreen(testing?Garage:Editor); testing=false; }
    else if (versus) { versus=0; setScreen(Hub); }
    else setScreen(Select);
    training=demo=false;
    markCount=0;
    flash=fade=markerHint=0;
    sound(Click);
}

void Game::reset(bool fromMark) {
    player=fromMark && markCount ? marks[markCount-1] : Player{};
    if (custom && !(fromMark && markCount)) {
        player.mode=onlineMap?Cube:Mode(profile.body);
        if (flying(player.mode) || player.mode==Swing || player.mode==Wave || player.mode==Saucer) {
            player.y=120;
            player.grounded=false;
        }
    }
    trailCount=trailIndex=0;
    player.held=false;
    player.buffer=0;
    demoPos=0;
    ++tries;
    if (!demo && !custom && !training && !versus) { ++profile.visits; ++profile.sequence; }
    camera=freeRun(player.mode) ? bound(player.y-155,-78,600) :
        player.bottom+(player.mode==Ball ? 120:150)-184;
    flash=fade=markerHint=0;
    setScreen(Playing);
}

void Game::start(bool practiceMode, bool autoPlay) {
    if (!custom && !loadStage(profile.selected)) { missingCatalog=true; return; }
    training=practiceMode;
    demo=autoPlay;
    tries=markCount=0;
    reset(false);
    sound(Click);
}

void Game::collision(Result r) {
    if (onlineMap) onlineResult(r==Won);
    int idx=profile.selected;
    if (versus) {
        int result=player.percent(level());
        if (versus==1) first=result; else second=result;
        sound(r==Won ? Finish:Crash);
        open(DuelScore,Hub);
        return;
    }
    if (training && !custom && profile.practiced[idx]<player.percent(level())) {
        profile.practiced[idx]=player.percent(level());
        ++profile.sequence;
    }
    if (!training && !demo && !custom) {
        if (r==Won) ++profile.clears; else ++profile.deaths;
        ++profile.sequence;
        int percent=r==Won ? 100:player.percent(level());
        uint8_t coins=r==Won ? (profile.coins[idx]|player.coins) : profile.coins[idx];
        if (percent>profile.best[idx]) profile.orbs+=percent-profile.best[idx];
        if (r==Won) {
            // The local set has only 55 unique stars. Replays advance the
            // selected path, without duplicating stars or level rewards.
            uint8_t& earned=profile.pathStars[profile.path];
            int rank=earned/10;
            int total=earned+levels[idx].stars;
            earned=total>100?100:total;
            if (earned/10>rank) profile.diamonds+=5;
        }
        if (percent>profile.best[idx] || coins!=profile.coins[idx]) {
            if (percent>profile.best[idx]) profile.best[idx]=percent;
            profile.coins[idx]=coins;
        }
    }
    if (r==Won) {
        sound(Finish);
        setScreen(Victory);
    } else {
        sound(Crash);
        setScreen(Broken);
    }
}

void Game::follow() {
    float target=freeRun(player.mode) ?
        bound(player.y-(player.inverted ? 187 : 147),-78,700):
        player.bottom+(player.mode==Ball ? 120:150)-184;
    if (freeRun(player.mode) && target>-78) {
        if (target>camera) target=bound(target-42,camera,700);
        else target=bound(target+26,-78,camera);
    }
    camera+=(target-camera)*.037f;
}

AudioState Game::audio() const {
    AudioState a;
    a.volume=profile.enabled ? profile.volume:0;
    a.musicVol=profile.musicVol;
    a.fxVol=profile.fxVol;
    a.effectNo=effectNo;
    a.effect=effect;
    if (screen==Playing) {
        a.track=onlineMap?(webTrack?webTrack:-1):profile.selected+1;
        a.tick=player.tick;
    } else if (screen==Panel && page==Songs && jukebox>=0) {
        a.track=jukebox; a.tick=songTick;
    } else if (front() && (profile.settings&MenuSong)) {
        a.track=0; a.tick=menuTick;
    }
    return a;
}

void Game::addMark() {
    if (markCount==12) {
        for (int j=1;j<12;++j) marks[j-1]=marks[j];
        --markCount;
    }
    marks[markCount++]=player;
    markerHint=160;
}

void Game::advance(int ticks, unsigned input) {
    if (missingCatalog) {
        if (input&Back) quit=true;
        return;
    }
    unsigned press=input & ~last;
    if ((input&Digit)&&((input^last)&0x0f000000))press|=Digit;
    if (input&Typed) press=input;
    const unsigned heldNav=input&(Up|Down|Left|Right|Prev|Next|Mark|Undo);
    if (!heldNav || (press&heldNav)) repeat=70;
    else if (front() && (repeat-=ticks)<=0) { press|=heldNav; repeat=22; }
    last=input;
    clock=(clock+ticks)%1440000;
    subsecond+=ticks;
    if (subsecond>=Rate) {
        unsigned minutes=profile.elapsed/60;
        profile.elapsed+=subsecond/Rate;
        subsecond%=Rate;
        if (profile.elapsed/60!=minutes && (profile.cooldown(0)||profile.cooldown(1))) ++profile.sequence;
    }
    age+=ticks;
    if (volumeHint>0) volumeHint-=ticks;
    if (markerHint>0) markerHint-=ticks;
    if (flash>0) flash-=ticks;
    if (fade>0) fade-=ticks;
    if (hint>0) hint-=ticks;
    if (press&(Mute|Quieter|Louder)) {
        if (press&Mute) profile.enabled^=1;
        if (press&Quieter) {
            if (profile.volume>1) --profile.volume;
            else profile.enabled=false;
        }
        if (press&Louder) {
            if (profile.enabled && profile.volume<5) ++profile.volume;
            profile.enabled=true;
        }
        ++profile.sequence;
        volumeHint=230;
    }
    if (front()) {
        menuTick=(menuTick+ticks)%12000000;
        if (screen==Panel && page==Songs && jukebox>=0) {
            songTick+=ticks;
            if (jukebox && songTick>=int((levels[jukebox-1].finish-15)/(baseSpeed*.9f*.25f))) songTick=0;
        }
        if (press) navigate(press);
        return;
    }
    if (press&Back) { select(); return; }
    if ((press&Retry) && !versus) { reset(training); return; }
    if (screen==Victory) {
        if (press&(Accept|Right|Jump)) {
            if (press&(Right|Accept)) {
                if (!custom) profile.selected=(profile.selected+1)%Count;
                ++profile.sequence;
                select();
            } else reset(false);
        }
        return;
    }
    if (screen==Broken) {
        if ((age>=152 && (demo || (profile.settings&AutoRetry))) || (age>=33 && (press&(Accept|Jump)))) reset(training);
        return;
    }
    if ((press&Train) && !versus) { start(!training); return; }
    if (press&Accept) {
        sound(Click);
        setScreen(screen==Pause ? Playing:Pause);
        return;
    }
    if (screen==Pause) return;
    if (demo && (press&Jump)) { start(); return; }
    if (training && (press&Mark)) {
        addMark();
        sound(Click);
    }
    if (training && (press&Undo)) {
        if (markCount) --markCount;
        reset(true);
        markerHint=160;
        return;
    }
    for (int i=0;i<ticks;++i) {
        bool down=input&Jump;
        if (demo) {
            down=player.held;
            if (player.tick==demos[profile.selected][demoPos]*4) {
                down=!down;
                ++demoPos;
            }
        }
        const auto oldCoins=player.coins;
        const bool onFloor=player.grounded;
        const int oldPort=player.lastPortal, oldPad=player.lastPad, oldOrb=player.lastOrb;
        const auto before=player.mode;
        const bool flip=player.mirrored;
        if (!(player.tick&3)) {
            trailY[trailIndex]=player.y;
            trailIndex=(trailIndex+1)%25;
            if (trailCount<25) ++trailCount;
        }
        Result result=player.step(level(),down);
        if (!demo && !training && !custom && !versus && down && onFloor && !player.grounded) ++profile.jumps;
        if (training && (profile.settings&AutoMark) && player.grounded && result==Running &&
            player.tick>(markCount ? marks[markCount-1].tick:0)+680) addMark();
        if (oldCoins!=player.coins) { sound(Pickup); flash=30; }
        if (player.lastPortal!=oldPort && (before!=player.mode || flip!=player.mirrored)) fade=30;
        if (oldPad!=player.lastPad || oldOrb!=player.lastOrb) flash=22;
        follow();
        if (result!=Running) { collision(result); break; }
    }
}
}
