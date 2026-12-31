"""Verify that the exported map permits travel from the farmhouse and back."""
from pathlib import Path
import re,struct
root=Path(__file__).parent
def table(s):
    return [tuple(map(int,m.split(','))) for m in re.findall(r'\{([-\d,]+)\}',s)]
areas,gates=map(table,(root/'world.inc').read_text().split('constexpr u8 guests')[0].split('constexpr Gate'))
def check(season,report=False):
    grids=[];doors=[]
    with (root/'BinDeck/Games/SDV/world.bin').open('rb') as f:
        for z in range(82):
            pos,w,h,_,_,start,count=areas[4*(z if z<40 else z+43)+season]
            f.seek(pos*512)
            grid={(i%w,i//w)for i,(v,) in enumerate(struct.iter_unpack('<H',f.read(w*h*2)))if v&0x6000}
            if not z:
                for x,y,n in [(49,11,6),(39,11,7),(25,15,7)]:
                    grid.difference_update((a,b)for a in range(x,x+n)for b in range(y-2,y+1))
            grids.append(grid)
            doors.append({(x,y):(a,b,c)if a<72 else (a,*areas[4*(a+43)][3:5]) for x,y,a,b,c,_ in gates[start:start+count]})
            if z>=72:
                # Lava passages can be cooled with the watering can.
                f.seek(pos*512)
                grid.update((i%w,i//w)for i,(v,) in enumerate(struct.iter_unpack('<H',f.read(w*h*2)))if v&0x8000)
            if z==3:doors[-1][96,50]=(67,9,13)
            if z==67:doors[-1][9,12]=(68,13,14)
    def arrive(z,x,y):
        for r in range(32):
            for j in range(-r,r+1):
                for k in (-1,1):
                    a=x+j;b=y+k*(r-abs(j))
                    if (a,b) in grids[z]:return z,a,b
        raise ValueError((z,x,y))
    start=(0,64,16);q=[start];seen=set(q);reverse={}
    for z,x,y in q:
        for a,b in [(x-1,y),(x+1,y),(x,y-1),(x,y+1)]:
            if (a,b) in doors[z]:v=arrive(*doors[z][a,b])
            elif (a,b) in grids[z]:v=(z,a,b)
            else:continue
            reverse.setdefault(v,[]).append((z,x,y))
            if v not in seen:seen.add(v);q.append(v)
    home=[start];can=set(home)
    for p in home:
        for v in reverse.get(p,[]):
            if v not in can:home.append(v);can.add(v)
    missing=set(range(82))-{p[0]for p in seen}-{9,11,32}
    bad=seen-can
    print(season,len(seen),'missing',missing,'trapped',len(bad),{j for j,x,y in bad})
    if report:
        for z,d in enumerate(doors):
            for (x,y),v in d.items():
                if v[0]>=40 and not any((z,x+a,y+b) in seen for a,b in [(0,1),(0,-1),(1,0),(-1,0)]):
                    g=[(a,b) for i,a,b in seen if i==z]
                    print('gate',z,x,y,v,'nearest',min(g,key=lambda p:abs(p[0]-x)+abs(p[1]-y)) if g else '-')
        return can
    for z,x,y in [(4,5,19),(8,23,10),(8,17,4),(12,8,20),(13,12,16),(14,5,6),(15,11,20),(16,3,15),(1,7,7)]:
        if (z,x,y) not in can:print('check interaction',z,x,y)
    return not missing and not bad
def nuts():
    import random
    valid=check(0,True);rng=random.Random(741)
    picked=[(41,21,32),(41,18,8),(42,17,45),(42,22,25)]
    for z,n in [(41,9),(42,8),(44,3),(45,12),(48,20),(54,6),(55,3),(47,1),(52,1),(50,1),(51,1)]:
        grid=sorted(t for t in valid if t[0]==z and t[1]>1 and t[2]>3 and not (z==48 and (t[1]>=104 or (70<=t[1]<=98 and 33<=t[2]<=64)))
                    and not(z==41 and 9<=t[1]<=34 and 15<=t[2]<=30))
        rng.shuffle(grid)
        for t in grid:
            if sum(v[0]==z for v in picked)>=n:break
            if all(a!=z or abs(t[1]-b)+abs(t[2]-c)>3 for a,b,c in picked):picked.append(t)
    assert len(picked)==65 and set(picked)<=valid,(len(picked),set(picked)-valid)
    (root/'nuts.inc').write_text('constexpr Place walnuts[]={'+','.join('{%d,%d,%d}'%p for p in picked)+'};\n')
if __name__=='__main__':
    assert all(check(j)for j in range(4))
    nuts()
