"""Shared PCK, geometry extraction, texture and sound utilities for the 3D port."""
import os
import struct
import subprocess
import wave
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.signal import resample_poly
from pack import Pack,default

root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
work=tmp/'br3d-assets'
work.mkdir(exist_ok=True)
dest=root/'BinDeck/Games/B3'
dest.mkdir(parents=True,exist_ok=True)
game=Path(os.environ.get('BR_EXE',default))
pack=Pack(game)

def extract():
    exe=tmp/'br-43/Godot_v4.3-stable_win64_console.exe'
    with (work/'converter.log').open('wb') as log:
        subprocess.run([exe,'--headless','--quit','--script','convert.gd','--',game,work],
                       cwd=root,check=True,stderr=log,timeout=60)

@lru_cache(None)
def texture(text,mode='RGB'):
    data=pack.read(next(x for x in pack.entries if x.endswith('.ctex') and text in x))
    w,h,levels,fmt=struct.unpack_from('<HHII',data,40)
    if fmt not in (17,19):
        raise ValueError(f'Unsupported texture format {fmt}')
    return Image.frombytes('RGBA',(w,h),data[52:],'bcn',(fmt-16,'DXT1' if fmt==17 else 'DXT5')).convert(mode)

def sound(name,n):
    with wave.open(str(work/(name+'.wav'))) as wav:
        samples=np.frombuffer(wav.readframes(wav.getnframes()),'<i2').reshape(-1,wav.getnchannels()).mean(1)
        samples=resample_poly(samples,16000,wav.getframerate())[:n]
    samples[-100:]*=np.linspace(1,0,100)
    samples*=86/max(abs(samples))
    return np.pad(samples.astype('i1'),(0,n-len(samples))).tobytes()
