from content import *
import subprocess,imageio_ffmpeg
# The mobile XWB stores mono MS ADPCM in 38-byte blocks (64 samples).
def decode(bank,index):
    head=struct.unpack_from('<6I',bank,148+index*24)
    samples,fmt,off,n,_,_=head
    rate=fmt>>5&262143
    start=struct.unpack_from('<I',bank,44)[0]+off
    raw=bank[start:start+n]
    assert len(raw)==n and n%38==0 and max(raw[::38])<=6
    extra=struct.pack('<HH14h',64,7,256,0,512,-256,0,0,192,64,240,0,460,-208,392,-232)
    form=struct.pack('<HHIIHHH',2,1,rate,rate*38//64,38,4,len(extra))+extra
    data=b'WAVEfmt '+struct.pack('<I',len(form))+form+b'data'+struct.pack('<I',n)+raw
    wav=b'RIFF'+struct.pack('<I',len(data))+data
    return subprocess.check_output([imageio_ffmpeg.get_ffmpeg_exe(),'-loglevel','error','-i','pipe:0',
        '-ar','16000','-ac','1','-f','s8','pipe:1'],input=wav)
if __name__=='__main__':
    buf=bytearray(512)
    for kind,idx,entries in [('wavebank',0,[19,4,12,16,243,0,25,27,8,2,14,26,61,28,17,5]),
                             ('music',32,[20,2,6,4,8,47,106,0,1,3,5,7])]:
        bank=z.read('assets/Content/XACT/'+kind+'.xwb')
        for j,k in enumerate(entries):
            pcm=decode(bank,k)
            print(kind,k,len(pcm))
            buf.extend(bytes(-len(buf)%512))
            struct.pack_into('<II',buf,(idx+j)*8,len(buf),len(pcm))
            buf.extend(pcm)
    (sd/'audio.bin').write_bytes(buf)
