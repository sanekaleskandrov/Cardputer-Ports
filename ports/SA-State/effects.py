"""Repack PCM from the supplied PC FEET/GENRL banks and the PS2 lowrider event."""
from assets import out,read,np,struct
from scipy.signal import resample_poly
from math import gcd

# Vehicle ID 400..611: compact looping engine banks and GENRL horn indices.
# Mapping: gta-reversed VehicleAudioSettings, eSoundBank and SoundIDs.
motors=bytes.fromhex(
    '620725535e56535350565e252d888866880c5e5c565e5e8d4b0c56508866152053504b8a0720192d8d765e534656156876858a66151515508d3f0788367c768b6a6c10102f68622f1515222d3607585e6612888d150a58555562625e5e1525625c558d53076c2564466266568812128736365353075c2d8a8a727c285388190750193958445c224b2d83834d19102d5e534b19070c5e1907888719644646075c5656070c705c5c2d7283833d3d507e22108a2062567c880a8a5628078d5c838a8a368a155656566219502564105e81818188818a')
horns='72297344521822787012537560894305993015471059930010080009413206110052609100480327807201900553703580326037254740000099483007664438521742372000327798310286707299837330023770011453504726410875460000002274793857000300'
assert len(motors)==len(horns)==212
bank=list(struct.iter_unpack('<B3xII',read('audio/config/banklkup.dat')))
data=[read('audio/sfx/'+name) for name in ('feet','genrl')]
def clip(b,i):
    file,offset,size=bank[b]
    blob=data[file]
    count=struct.unpack_from('<I',blob,offset)[0]
    assert 0<=i<count
    start,loop,hz=struct.unpack_from('<IiH',blob,offset+4+i*12)
    end=struct.unpack_from('<I',blob,offset+16+i*12)[0] if i+1<count else size
    pcm=np.frombuffer(blob,'<i2',(end-start)//2,offset+4804+start).astype(float)
    g=gcd(16000,hz)
    wave=resample_poly(pcm,16000//g,hz//g)
    assert wave.std()>1
    wave*=min(16,19000/np.percentile(abs(wave),99.98))
    return np.clip(wave,-28000,28000).astype('<i2'),round(max(0,loop)*16000/hz)

def build():
    from cinema import stream_audio
    entries=[(0,2),(0,1),(5,0),(5,1),(60,4),(60,6),(60,0),(59,16),
             (39,20),(39,25),(138,40),(138,33),(138,24),(52,0),(138,38),
             (143,6),(143,24),(143,21),(143,0),(143,17),(143,3),(143,26),
             (143,55),(105,0),(74,10),(39,29)]
    entries.extend((74,i) for i in range(10))
    engines=sorted(set(motors))
    entries.extend((i,10 if i==138 else 0) for i in engines)
    beats=[]
    song=stream_audio(175,beats)
    # Keep an introductory bar, the first 32 cues and a short tail.
    start=beats[0][0]-2400
    events=[(ms-start,key) for ms,key in beats[:32]]
    assert len(events)==32 and all(1<=k<=4 for _,k in events)
    with (out/'effects.bin').open('wb') as fp:
        fp.write(b'SFX1')
        for b,h in zip(motors,horns):fp.write(bytes([37+engines.index(b),27+int(h)]))
        fp.seek(2048)
        fp.write(b''.join(struct.pack('<HH',ms,key) for ms,key in events))
        fp.seek(2560)
        for i,(b,s) in enumerate(entries,1):
            wave,loop=clip(b,s)
            assert 0<=loop<len(wave)
            pos=fp.tell()
            fp.seek(512+12*i);fp.write(struct.pack('<III',pos,len(wave),loop))
            fp.seek(pos);fp.write(wave.tobytes());fp.write(bytes(-fp.tell()%512))
        pos=fp.tell();fp.seek(512);fp.write(struct.pack('<I',pos))
        fp.seek(pos);fp.write(song[start*16:(beats[31][0]+1200)*16].tobytes())
        print(len(entries),'effects,',len(engines),'engine banks,',len(events),'cues,',fp.tell(),'bytes')
if __name__=='__main__':build()
