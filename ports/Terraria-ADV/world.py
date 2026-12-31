"""Import the supplied version-230 tutorial world, including tile runs and containers."""
from source import *
from collections import Counter

def decode():
    data=assets[paths['tutorial/world']].read().m_Script.encode('utf8','surrogateescape')
    assert data[:12]==b'\xe6\0\0\0relogic\x02'
    offsets=struct.unpack_from('<11i',data,26)
    sx,sy=struct.unpack_from('<ii',data,305)
    H,W=struct.unpack_from('<ii',data,offsets[0]+64)
    print('Map',W,H,'spawn',sx,sy)
    assert (W,H)==(4200,1200)
    frames=[bool(data[72+(t>>3)]&(1<<(t&7)))for t in range(623)]
    tiles=np.full((W,H),-1,dtype='i2');walls=np.zeros_like(tiles);liquid=np.zeros_like(tiles)
    pos=offsets[1]
    for x in range(W):
        y=0
        while y<H:
            a=data[pos];pos+=1;b=c=0
            if a&1:
                b=data[pos];pos+=1
                if b&1:c=data[pos];pos+=1
            t=-1;wall=water=0
            if a&2:
                t=data[pos];pos+=1
                if a&32:t+=data[pos]<<8;pos+=1
                if frames[t]:pos+=4
                if c&8:pos+=1
            if a&4:
                wall=data[pos];pos+=1
                if c&16:pos+=1
            if a&24:water=(a>>3)&3;pos+=1
            if c&64:wall+=data[pos]<<8;pos+=1
            n=1
            if a&192:
                n+=data[pos];pos+=1
                if a&128:n+=data[pos]<<8;pos+=1
            if t>=0:tiles[x,y:y+n]=t
            if wall:walls[x,y:y+n]=wall
            if water:liquid[x,y:y+n]=water
            y+=n
        assert y==H,(x,y,pos)
    assert pos==offsets[2]
    count,slots=struct.unpack_from('<HH',data,pos);pos+=4;chests=[]
    for k in range(count):
        x,y=struct.unpack_from('<ii',data,pos);pos+=8
        size=data[pos];pos+=1+size
        items=[]
        for i in range(slots):
            number=struct.unpack_from('<H',data,pos)[0];pos+=2
            if number:
                item=struct.unpack_from('<i',data,pos)[0];pos+=5;items.append((item,number))
        chests.append([x,y,items])
    assert pos==offsets[3]
    print(len(chests),'chests',chests[0])
    np.savez(work/'map.npz',tiles=tiles,walls=walls,liquid=liquid)
    (work/'chests.json').write_text(__import__('json').dumps(chests))
    print(Counter(tiles.ravel().tolist()).most_common(65))
    for row in tiles[sx-24:sx+25,sy-10:sy+10].T:print(''.join({-1:' ',0:'D',1:'#',2:'=',3:',',5:'T',4:'i'}.get(t,'?') for t in row))
if __name__=='__main__':decode()
