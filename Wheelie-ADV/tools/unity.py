"""Read the Unity 2020 scene files of the supplied Wheelie Challenge Android build."""
from pathlib import Path
import os,sys,re,hashlib,zipfile,collections
base=Path(os.environ.get("TEMP","."))/"opencode"
sys.path.insert(0,str(base/"frl-tools"))
import UnityPy
work=base/"wheelie"
data=work/"Data"
root=Path(__file__).resolve().parents[1]
sha="9a9197d828a35c241ab3cd0be71e5a12843f4f1538a095ce75bc947e46ba41c4"
apk=Path.home()/"Downloads/com.tomico.wheeliechallenge_1.69_94.apk"
def unpack(source=apk):
    if hashlib.sha256(source.read_bytes()).hexdigest()!=sha:
        raise ValueError("Expected Wheelie Challenge 1.69 build 94")
    data.mkdir(exist_ok=True,parents=True)
    with zipfile.ZipFile(source) as z:
        prefix="assets/bin/Data/"
        entries=collections.defaultdict(list)
        for key in z.namelist():
            if not key.startswith(prefix):continue
            name=key[len(prefix):]
            if not re.fullmatch(r'(?:level\d+|sharedassets\d+\.(?:assets|resource)|globalgamemanagers(?:\.assets)?|resources\.assets|unity default resources)(?:\.split\d+)?',name):continue
            name,_,part=name.partition(".split")
            entries[name].append((int(part or 0),key))
        for name,parts in entries.items():
            with (data/name).open("wb") as out:
                for i,(part,key) in enumerate(sorted(parts)):
                    assert part==i
                    out.write(z.read(key))
def load(*files):
    return UnityPy.load(*[str(data/f) for f in files])
def scene(i):
    return load(f"level{i}",f"sharedassets{i}.assets")
if __name__=="__main__":
    unpack(Path(sys.argv[1]) if len(sys.argv)>1 else apk)
    for k in ["globalgamemanagers.assets","resources.assets","level0","level1","level2","level3","level4","level5","level6","level7","level8","level20","level21","sharedassets0.assets","sharedassets1.assets","sharedassets2.assets","sharedassets3.assets","sharedassets4.assets","sharedassets7.assets","sharedassets21.assets"]:
        if not (data/k).exists():continue
        env=load(k)
        print(k,dict(collections.Counter(o.type.name for o in env.objects)))
