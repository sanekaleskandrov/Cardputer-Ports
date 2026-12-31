"""Verify that no rendered triangle straddles two independently moving parts."""
from pathlib import Path
import struct
import numpy as np

sd=Path(__file__).parent/'BinDeck/Games/TLD'
data=(sd/'scenes.bin').read_bytes()
rigs=(sd/'rigs.bin').read_bytes()
_,count,tab=struct.unpack_from('<4sII',data)
assert len(rigs)==count*2560
total=vehicles=0
for i,(off,size,_,_,name) in enumerate(struct.iter_unpack('<IIHH36s',data[tab:])):
    if not any(rigs[i*2560:(i+1)*2560]):continue
    vehicles+=1
    nv,nf=struct.unpack_from('<HH',data,off)
    tags=np.frombuffer(rigs,'u1',nv,i*2560+384)
    faces=np.frombuffer(data,'<u2',nf*4,off+4+nv*6).reshape(-1,4)[:,:3]
    assert 0<tags.max()<24 and not np.ptp(tags[faces],axis=1).any(),name
    wheels=[j for j in set(tags) if struct.unpack_from('<i',rigs,i*2560+int(j)*16)[0]==4]
    assert len(wheels)>=(2 if name.startswith((b'BIKE',b'UTAN'))else 4),name
    total+=nf
    print(name.rstrip(b'\0').decode(),nv,nf,'joints',len(set(tags)) - 1)
assert vehicles==29
print(total,'triangles checked, all rigid')
