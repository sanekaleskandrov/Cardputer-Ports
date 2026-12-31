"""Read the supplied Android build as data only. Reassemble Unity split files in order."""
from pathlib import Path
import os,sys,zipfile,shutil,re,json,struct
from collections import Counter
sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/side-tools'))
import UnityPy
import numpy as np
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parent
work=Path(os.environ.get('GRANNY_WORK','D:/GoldDeck-Work/granny93'))
work.mkdir(exist_ok=True,parents=True)
dest=root/'BinDeck/Games/GRN'
dest.mkdir(exist_ok=True,parents=True)
def unpack(path):
    with zipfile.ZipFile(path) as x, (work/'base.apk').open('wb') as f:
        with x.open('com.dvloper.granny-93.apk') as src:shutil.copyfileobj(src,f)
    with zipfile.ZipFile(work/'base.apk') as apk:
        groups={}
        for n in apk.namelist():
            if not n.startswith('assets/bin/Data/'):continue
            name,_,ix=Path(n).name.partition('.split')
            if name.startswith(('level','sharedassets','globalgamemanagers','unity default','unity_builtin')) or len(name)==32:
                groups.setdefault(name,[]).append((int(ix or 0),n))
        for name,parts in groups.items():
            with (work/name).open('wb') as out:
                for i,(ix,n) in enumerate(sorted(parts)):
                    assert i==ix
                    with apk.open(n) as src:shutil.copyfileobj(src,out)
def load(name):
    return UnityPy.load(str(work/name)).file
def inventory():
    for path in sorted(work.iterdir()):
        if not (path.name.startswith(('level','sharedassets','globalgamemanagers','unity')) or len(path.name)==32) or path.suffix in ('.resource','.resS','.txt'):continue
        f=load(path.name)
        if not hasattr(f,'objects'):continue
        stats=Counter(o.type.name for o in f.objects.values())
        lines=[]
        for i,o in f.objects.items():
            try:name=o.peek_name() or ''
            except Exception:name=''
            lines.append(f'{i} {o.type.name} {name}')
        (work/(path.name+'.txt')).write_text('\n'.join(lines),'utf8')
        if len(stats)>1 or 'Mesh' in stats or 'Texture2D' in stats:print(path.name,str(f.unity_version),dict(stats),[e.path for e in f.externals][:9])
if __name__=='__main__':
    if len(sys.argv)>1:unpack(sys.argv[1])
    inventory()
