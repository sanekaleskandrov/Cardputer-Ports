from assets import *
import subprocess,soundfile
from scipy.signal import resample_poly
from concurrent.futures import ThreadPoolExecutor
tracks='crazydave chooseyourseeds day night pool fog roof boss loonboon cerebrawl conveyor zengarden'.split()
clips=[(name,obb.read('music/'+name+'.sps')) for name in tracks]+list(samples())
def convert(item):
    name,b=item
    src=work/(name+('.sps' if name in tracks else '.snr'))
    wav=src.with_suffix('.wav')
    if not wav.exists():
        src.write_bytes(b)
        subprocess.run([work/'vgm/vgmstream-cli.exe','-i','-o',wav.name,src.name],cwd=work,stdout=subprocess.DEVNULL,check=True)
    a,rate=soundfile.read(wav,dtype='float32',always_2d=True)
    a=resample_poly(a.mean(1),8000,rate)
    return np.clip(np.round(a*(118/max(.04,abs(a).max()))),-125,125).astype('i1').tobytes()
with ThreadPoolExecutor(4) as pool, (out/'AUDIO.PCM').open('wb') as bank,(root/'clips.h').open('w') as f:
    print('enum ClipId {'+','.join('s_'+k for k,_ in clips)+'};',file=f)
    print('constexpr struct Clip {unsigned offset,length;} clips[]={',file=f)
    for data in pool.map(convert,clips):
        assert data
        print('{%d,%d},'%(bank.tell(),len(data)),file=f)
        bank.write(data);bank.write(bytes(-bank.tell()%512))
    print('};',file=f)
    print(len(clips),'clips',bank.tell(),'bytes')
