from source import *
from content import sounds,music
from concurrent.futures import ThreadPoolExecutor
import subprocess,soundfile
from scipy.signal import resample_poly
vgm=Path(os.environ.get('VGMSTREAM',str(Path(os.environ['TEMP'])/'opencode/pvz/vgm/vgmstream-cli.exe')))
streams={o.peek_name():o.read().m_Resource for o in assets.values() if o.type.name=='AudioClip'}
data=(work/'resources.resource').read_bytes()
def decode(name):
    r=streams[name];fsb=data[r.m_Offset:r.m_Offset+r.m_Size]
    assert fsb.startswith(b'FSB5')
    (work/(name+'.fsb')).write_bytes(fsb)
    subprocess.run([vgm,'-i','-o',name+'.wav',name+'.fsb'],cwd=work,check=True,stdout=subprocess.DEVNULL)
    a,hz=soundfile.read(work/(name+'.wav'),dtype='float32',always_2d=True)
    a=resample_poly(a.mean(1),8000,hz)
    return np.clip(a*(110/max(.08,abs(a).max())),-126,126).astype('i1').tobytes()
names=['Music_'+str(n) for n in music]+sounds
with ThreadPoolExecutor(3) as pool,(dest/'audio.bin').open('wb') as bank:
    bank.write(bytes(512))
    for i,buf in enumerate(pool.map(decode,names)):
        bank.write(bytes(-bank.tell()%512));pos=bank.tell();bank.write(buf)
        bank.seek(i*8);bank.write(struct.pack('<II',pos,len(buf)));bank.seek(0,2)
    print(len(names),'clips',bank.tell(),'bytes')
