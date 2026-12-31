"""Repack the supplied Godot sound effects for libsndfile, then mix down for ADV."""
import io
import struct
import soundfile
import numpy as np
from scipy.signal import resample_poly
from assets import dest,pack,root,sound

def crc_entry(value):
    value<<=24
    for _ in range(8):
        value=((value<<1) ^ (0x04c11db7 if value>>31 else 0))&0xffffffff
    return value

crc_table=[crc_entry(i) for i in range(256)]
def ogg(data):
    pos=data.index(b'OggPacketSequence\0')+18
    def take(fmt):
        nonlocal pos
        val=struct.unpack_from('<'+fmt,data,pos)
        pos+=struct.calcsize('<'+fmt)
        return val
    _,prop,kind,count=take('4I')
    assert prop==2 and kind==30
    pages=[]
    for _ in range(count):
        kind,n=take('II')
        assert kind==30
        lacing=bytearray()
        payload=bytearray()
        for _ in range(n):
            typ,size=take('II')
            assert typ==31
            payload+=data[pos:pos+size]
            pos+=(size+3)&~3
            lacing+=bytes([255])*(size//255)+bytes([size%255])
        pages.append(bytes([len(lacing)])+lacing+payload)
    assert take('III')==(3,48,count)
    result=bytearray()
    for i,granule in enumerate(take(f'{count}Q')):
        flags=(2 if not i else 4 if i==count-1 else 0)
        page=bytearray(struct.pack('<4sBBQIII',b'OggS',0,flags,granule,1,i,0))+pages[i]
        checksum=0
        for b in page:checksum=((checksum<<8)&0xffffffff)^crc_table[(checksum>>24)^b]
        struct.pack_into('<I',page,22,checksum)
        result+=page
    return io.BytesIO(result)

names=['kick door enter lobby','kick door enter backroom','rack shotgun','load single shell',
       'shell latch1','shell latch2','briefcase compartment show','briefcase compartment hide',
       'briefcase latch1','briefcase latch2','open briefcase','dealer break handcuffs',
       'player break handcuffs','defib blade move','defib discharge','drop shotgun testr']
names+=[who+' use '+what for who in ('player','dealer') for what in
        ('handsaw','magnifier','beer','cigarettes','handcuffs','medicine','burner phone','adrenaline','inverter')]
names+=['button_hover','button press3','button_start main','show cursor','dialogue click1',
        'dialogue click2','dialogue click3','dialogue click4','button death new','pill select1']
names+=['crt_player walk','crt_bootup2','crt_part click','crt_turn off display2','pill grab2',
        'pill choice audio','health counter bootup','defib bootup','heartbeat effect','car drive ambience']
names+=['round indicator hum','round indicator shut down','health counter reduce health','health counter error1']
names+=['defib motor','defib console beep']
names+=['signature machine bootup high pass','signature machine key press',
        'signature machine letter punch','signature machine shutdown1']
names+=['item grid indicator blip','check item_pickup','check item_place down',
        'gun foley1','blade cut','defib blade open','briefcase machine full 1.71s machine move start',
        'double or show','double or hide','god','health counter error2','health counter confirmation',
        'round blinker wave','dealer hands on table','shelldrop1','shelldrop2','shelldrop3']
data=bytearray(sound('temp gunshot_live',22000)+sound('temp gunshot_blank',2400)+sound('health counter beep2',2000))
offsets=[0,22000,24400,len(data)]
for name in names:
    key=next(x for x in pack.entries if '/'+name+'.ogg-' in x)
    frames,rate=soundfile.read(ogg(pack.read(key)),always_2d=True,dtype='float32')
    mono=resample_poly(frames.mean(1),16000,rate)
    limit={'signature machine bootup high pass':2.77,'god':1.65}.get(name)
    if limit:
        mono=mono[:int(limit*16000)]
        mono[-800:]*=np.linspace(1,0,800)
    data+=np.clip(np.rint(mono*125),-127,127).astype('i1').tobytes()
    offsets.append(len(data))
(dest/'FX.PCM').write_bytes(data)
(root/'effects.h').write_text('constexpr int offsets[]={'+','.join(map(str,offsets))+'};\n')
print(len(offsets)-1,'effects,',len(data),'bytes')
for i,name in enumerate(('music main_gate modded','music main_you are presented','ambience_fluorescent light'),7):
    key=next(x for x in pack.entries if '/'+name+'.ogg-' in x)
    frames,rate=soundfile.read(ogg(pack.read(key)),always_2d=True,dtype='float32')
    pcm=np.clip(np.rint(resample_poly(frames.mean(1),16000,rate)*126),-127,127).astype('i1')
    (dest/f'M{i}.PCM').write_bytes(np.pad(pcm,(0,-len(pcm)%1024)).tobytes())
