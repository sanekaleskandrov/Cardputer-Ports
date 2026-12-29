#include "physics.h"

namespace gd {
int Player::percent(const Level& l) const {
    return (int)bound((x-15)*100/(l.finish-15), 0, 100);
}

// Coordinates are in the original 30-unit grid. Positive Y points up.
// Four steps per 60 Hz frame; no accumulated error in X and no dependence on LCD speed.
Result Player::step(const Level& l, bool down) {
    constexpr float dt = .25f;
    ++tick;
    x = 15 + tick*(baseSpeed*.9f*dt);
    if (buffer) --buffer;
    if (grace) --grace;
    if (down && !held) buffer=16;
    held=down;
    if (grounded) grace=4;
    if (mode==Cube && (grounded || grace) && (down || buffer)) {
        vy = inverted ? -jumpSpeed : jumpSpeed;
        grounded=false;
        buffer=grace=0;
    } else if (mode==Saucer && buffer) {
        vy=inverted ? -7.7f:7.7f;
        buffer=0;
    } else if (mode==Swing && buffer) {
        inverted=!inverted;
        buffer=0;
    } else if (mode==Robot && buffer && (grounded || grace)) {
        vy=inverted ? -7.f:7.f;
        buffer=grace=0;
        thrust=32;
    } else if (mode==Spider && grounded && buffer) {
        inverted=!inverted;
        buffer=grace=0;
        vy=0;
        float target=inverted ? ceiling()-15:bottom+15;
        for (int i=near;i<l.size && l.objects[i].x<=x+27;++i) {
            const auto& o=l.objects[i];
            if (!isSolid(o.id) || absolute(x-o.x)>27) continue;
            if (inverted && o.y-30>y && o.y-30<target) target=o.y-30;
            if (!inverted && o.y+30<y && o.y+30>target) target=o.y+30;
        }
        y=target;
    } else if (mode==Ball && grounded && buffer) {
        inverted=!inverted;
        vy=inverted ? 2.3f : -2.3f;
        grounded=false;
        buffer=grace=0;
    }

    const float priorY=y;
    const float dir=inverted ? -1.f : 1.f;
    if (flying(mode)) {
        float speed = vy*dir;
        speed += (down ? (speed<0 ? .56f : .45f) : (speed>0 ? -.53f : -.39f))*dt;
        vy=dir*bound(speed,-6.4f,8.f);
    } else if (mode==Wave) {
        vy=dir*(down ? 1.f:-1.f)*baseSpeed*.9f;
    } else if (mode==Swing) {
        vy=bound(vy-dir*.53f*dt,-8,8);
    } else if (mode==Robot && thrust && down) {
        vy+=dir*.59f*dt;
        --thrust;
    } else {
        thrust=0;
        vy=dir*bound(vy*dir-gravity*(mode==Ball ? .61f : 1.f)*dt, -15, 19);
    }
    y+=vy*dt;
    grounded=false;

    while (near<l.size && l.objects[near].x < x-62) ++near;
    int end=near;
    while (end<l.size && l.objects[end].x <= x+62) ++end;
    for (int i=near; i<end; ++i) {
        const Object& o=l.objects[i];
        const int id=o.id;
        const float ax=absolute(x-o.x), ay=absolute(y-o.y);
        const bool horizontal=o.flags&1;
        const int halfHeight=horizontal ? (id<=11 ? 12:29) : 56;
        if (isPortal(id) && i!=lastPortal && ax<(horizontal ? 50:27) && ay<halfHeight) {
            lastPortal=i;
            if (id==10 || id==11) {
                if (inverted!=(id==11)) {
                    inverted=id==11;
                    vy*=.5f;
                    grace=0;
                }
            } else if (id==45 || id==46) {
                mirrored=id==45;
            } else {
                mode=id==12 ? Cube : id==13 ? Ship : Ball;
                bottom=mode==Cube ? 0 : (float)((o.y-(mode==Ship ? 136 : 106))/30*30);
                if (bottom<0) bottom=0;
                vy=bound(vy*.55f, -6.4f, 7.f);
                grace=0;
            }
        } else if (id==142 && ax*ax+ay*ay<29*29) {
            coins|=1u<<(o.flags>>4);
        } else if (isPad(id) && i!=lastPad && ax<(horizontal ? 17:15) && ay<(horizontal ? 15:id==67 ? 21:17)) {
            lastPad=i;
            grace=0;
            if (id==67) {
                inverted=!(o.flags&8);
                vy=inverted ? 5.2f : -5.2f;
            } else {
                vy=(o.flags&8 ? -1.f : 1.f)*jumpSpeed*(id==140 ? .8f : mode==Ball ? .81f : 1.48f);
            }
        } else if (isOrb(id) && i!=lastOrb && buffer && ax*ax+ay*ay < 40*40) {
            lastOrb=i;
            grace=buffer=0;
            if (id==84) {
                inverted=!inverted;
                vy= inverted ? 3.4f:-3.4f;
            } else {
                vy=(inverted ? -1.f : 1.f)*jumpSpeed*(id==141 ? .72f : mode==Ball ? .76f : 1.12f);
            }
        }
    }

    const float radius=flying(mode) ? 12 : mode==Wave ? 6:15;
    if (y<bottom+radius && vy<=0) {
        if (freeRun(mode) && inverted) return Dead;
        y=bottom+radius;
        vy=0;
        grounded=!inverted;
    }
    if (!freeRun(mode) && y>ceiling()-radius && vy>=0) {
        y=ceiling()-radius;
        vy=0;
        grounded=inverted;
    }
    if (y>870 || y < -45) return Dead;
    for (int i=near; i<end; ++i) {
        const Object& o=l.objects[i];
        const int id=o.id;
        if (!isSolid(id)) continue;
        const float dx=absolute(x-o.x);
        const bool thin=id==40 || (id>=62 && id<=68);
        const float w=thin && (o.flags&1) ? 7:15;
        const float h=thin && !(o.flags&1) ? 7:15;
        if (dx>w+radius || absolute(y-o.y)>h+radius) continue;
        const float top=o.y+h+radius, low=o.y-h-radius;
        if (vy<=0 && priorY>=top-5.f && (!inverted || mode!=Cube)) {
            y=top; vy=0;
            grounded=!inverted;
        } else if (vy>=0 && priorY<=low+5.f && (inverted || mode!=Cube)) {
            y=low; vy=0;
            grounded=inverted;
        } else if (dx<w+6 && absolute(y-o.y)<h+6) {
            return Dead;
        }
    }
    for (int i=near; i<end; ++i) {
        const Object& o=l.objects[i];
        const int id=o.id;
        if (id!=8 && id!=9 && id!=39 && id!=103 && id!=61) continue;
        const float dx=absolute(x-o.x), dy=absolute(y-o.y);
        float w=3, h=7;
        if (id==9 || id==61) { w=13; h=4; }
        if (id==39) { w=3; h=3; }
        if (id==103) { w=2; h=4; }
        const float inset=flying(mode) ? 9.f : mode==Wave ? 5.f:13.f;
        if (dx<inset+((o.flags&1)?h:w) && dy<inset+((o.flags&1)?w:h)) return Dead;
    }
    if (mode==Ship) angle=-vy*5;
    else if (mode==Wave) angle=vy>0 ? -45 : vy<0 ? 45:0;
    else if (mode==Swing || mode==Jetpack || mode==Saucer) angle=-vy*2;
    else if (mode==Robot || mode==Spider) angle=0;
    else if (mode==Ball || !grounded) angle+=dir*(mode==Ball ? 2.55f:1.75f);
    else angle=(int)((angle+405)/90)*90-360;
    if (angle>360) angle-=360;
    if (angle<0) angle+=360;
    return x>=l.finish ? Won : Running;
}
}
