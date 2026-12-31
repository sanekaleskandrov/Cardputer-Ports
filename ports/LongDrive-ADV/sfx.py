"""Repage the player's Godot sound effects for libsndfile and downsample to mono."""
from resources import *
import soundfile as sf
from scipy.signal import resample_poly
from math import gcd

def checksum(data):
    a=0
    for v in data:
        a^=v<<24
        for i in range(8):a=(a<<1)^(0x04c11db7 if a&0x80000000 else 0)
        a&=0xffffffff
    return a

def read(name):
    k=one('/'+name+r'\.ogg-.*oggvorbisstr$')
    seq=resource(k)['packet_sequence'];raw=bytearray()
    for i,(page,g)in enumerate(zip(seq['packet_data'],seq['granule_positions'])):
        flags=(2 if i==0 else 0)|(4 if i==len(seq['packet_data'])-1 else 0)
        lengths=b''.join(bytes([255])*(len(p)//255)+bytes([len(p)%255]) for p in page)
        b=bytearray(struct.pack('<4sBBqIIIB',b'OggS',0,flags,g,1,i,0,len(lengths))+lengths+b''.join(page))
        struct.pack_into('<I',b,22,checksum(b));raw.extend(b)
    data,rate=sf.read(io.BytesIO(raw),always_2d=True)
    d=gcd(rate,8000);a=resample_poly(data.mean(1),8000//d,rate//d)
    return (a*119/max(abs(a).max(),.001)).astype('i1').tobytes()

names='motorsound starter handbrake brakesound duda open_door close_door open_trunk close_trunk carbodyhit1 tldmenubuttonsound_up tldmenubuttonsounddown stepsand01 steproad01 open_can nyulattack1 nyuldie coolantboil splash'.split()
with (sd/'audio.bin').open('wb') as bank:
    bank.write(bytes(512));rows=[]
    for name in names:
        data=read(name)
        if not rows:data=data[:16384]
        print(name,len(data))
        rows.append(struct.pack('<II',bank.tell(),len(data)))
        bank.write(data)
    bank.seek(0);bank.write(b''.join(rows))
