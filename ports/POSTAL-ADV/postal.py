"""Read original POSTAL Plus files directly from the supplied local game."""
from pathlib import Path
import os, io, struct, configparser
import numpy as np
from PIL import Image

root=Path(__file__).resolve().parent
game=Path(os.environ.get('POSTAL_DIR','D:/Steam/steamapps/common/POSTAL1'))
res=game/'res'
work=Path(os.environ['TEMP'])/'opencode/postal-assets'
dest=root/'BinDeck/Games/P1'
for path in [work,dest]:path.mkdir(parents=True,exist_ok=True)

class Sak:
    def __init__(self,path):
        self.path=res/path
        self.table={}
        with self.path.open('rb') as f:
            magic,version,n=struct.unpack('<4sIH',f.read(10))
            assert (magic,version)==(b'SAK ',1)
            items=[]
            for i in range(n):
                name=bytearray()
                while True:
                    c=f.read(1)
                    if c==b'\0':break
                    assert c and len(name)<512
                    name+=c
                items.append((name.decode('latin1').lower(),struct.unpack('<I',f.read(4))[0]))
            items.sort(key=lambda pair:pair[1])
            items.append(('',self.path.stat().st_size))
            for (key,a),(_,b) in zip(items,items[1:]):
                assert f.tell()<=a<=b
                self.table[key]=a,b-a
    def __getitem__(self,key):
        off,size=self.table[key.lower()]
        with self.path.open('rb') as f:
            f.seek(off)
            data=f.read(size)
            assert len(data)==size
            return data
    def image(self,key):
        return Image.open(io.BytesIO(self[key]))

def rgb565(im):
    a=np.asarray(im.convert('RGB'),dtype=np.uint16)
    return (((a[:,:,0]>>3)<<11)|((a[:,:,1]>>2)<<5)|(a[:,:,2]>>3)).astype('>u2').tobytes()

config=configparser.ConfigParser(interpolation=None,strict=False)
config.read(res/'levels/postal plus realms.ini',encoding='latin1')
levels=[config[f'Realm{i}'] for i in range(1,17)]+[config[f'AddOn{i}'] for i in range(1,5)]+[config['JAddOn1'],config['JAddOn2'],config['RealmEnd']]
shell=Sak('shell/shell.sak')
models=Sak('game/game.sak')
audio=Sak('game/22050_16.sak')
