"""Read the supplied Unity player data without loading any of its native code."""
import os,sys
from pathlib import Path
from collections import defaultdict
sys.path.append(str(Path(os.environ.get('TEMP','.'))/'opencode/side-tools'))
import UnityPy
root=Path(__file__).resolve().parent
data=Path(os.environ.get('SIDE_DATA','D:/GoldDeck-Work/side-21228065'))
dest=root/'BinDeck/Games/SFX'
dest.mkdir(exist_ok=True,parents=True)

def assets():
    files=sorted(data.glob('*.assets'))
    env=UnityPy.load(*map(str,files))
    out=defaultdict(dict)
    for obj in env.objects:
        kind=obj.type.name
        if kind in ('Texture2D','Sprite','AudioClip','TextAsset','Mesh','Material','Font','AnimationClip'):
            name=obj.peek_name() or ''
            out[kind][name]=obj
    return out

if __name__=='__main__':
    for kind,items in assets().items():
        (data/(kind+'.txt')).write_text('\n'.join(sorted(items)),'utf8')
        print(kind,len(items))
