"""Read selected resources from the embedded Godot 4.8 pack, without running it."""
import io, os, struct, re, sys, collections
from pathlib import Path
root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode/tld'
sd=root/'BinDeck/Games/TLD'
for d in (tmp,sd):d.mkdir(parents=True,exist_ok=True)
exe=Path(os.environ.get('TLD_EXE',r'D:\Steam\steamapps\common\The Long Drive\TheLongDrive.exe'))
f=exe.open('rb')
f.seek(-12,2)
size,tag=struct.unpack('<Q4s',f.read(12))
assert tag==b'GDPC'
base=f.tell()-size-12
f.seek(base)
tag,fmt,major,minor,patch,flags,data,toc=struct.unpack('<4s5I2Q',f.read(40))
assert tag==b'GDPC' and fmt==4 and flags==2
f.seek(base+toc)
idx=io.BytesIO(f.read(size-toc))
def u():return struct.unpack('<I',idx.read(4))[0]
files={}
for _ in range(u()):
    name=idx.read(u()).rstrip(b'\0').decode()
    pos,n,flag=struct.unpack('<QQ16xI',idx.read(36))
    assert not flag and pos+n+data<=size
    files[name]=(base+data+pos,n)
def get(k):
    a,n=files[k];f.seek(a);return f.read(n)
def find(pattern):
    return [k for k in files if re.search(pattern,k,re.I)]
def one(pattern):
    items=find(pattern)
    if len(items)!=1:raise ValueError((pattern,items[:10]))
    return items[0]
if __name__=='__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    print(major,minor,patch,len(files),collections.Counter(k.split('.')[-1]for k in files).most_common(24))
    print(collections.Counter(k.split('/')[0] for k in files).most_common(36))
    (tmp/'inventory.txt').write_text('\n'.join(files),'utf8')
    for k in find(sys.argv[1] if len(sys.argv)>1 else r'(logo|cactus|asphalt|trabant|skoda|lada|golf|garage|gas_station).*\.import$')[:40]:
        print(k,files[k][1],get(k)[:14])
