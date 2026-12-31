"""Use the shared Fusion reader with the unmodified instance IDs of FNaF 3."""
from pathlib import Path
import os,sys,runpy,zipfile,hashlib,re
root=Path(__file__).resolve().parent
work=Path(os.environ.get('FN3_WORK','D:/GoldDeck-Work/fnaf3'))
work.mkdir(exist_ok=True,parents=True)
if __name__=='__main__' and len(sys.argv)>1:
    path=Path(sys.argv[1])
    assert hashlib.sha256(path.read_bytes()).hexdigest()=='fa0b0db7baf99bec8115671eede43210b8b4f1c0029cec52182be08e7667d274'
    with zipfile.ZipFile(path) as apk:
        for n in apk.namelist():
            if re.fullmatch(r'res/raw/(application\.ccn|s\d{4}\.(wav|ogg))',n):
                (work/Path(n).name).write_bytes(apk.read(n))
reader=runpy.run_path(str(root.parent/'UCN-ADV/source.py'),
    init_globals=dict(app_root=root,app_work=work,app_id='FN3',instance_mask=0))
globals().update({k:v for k,v in reader.items() if not k.startswith('_')})
if __name__=='__main__':
    inventory()
    print(list(subs)[:14],max(images),max(sounds))
