"""Repackage the user's ADV 0.3.1 data without transcoding."""
from pathlib import Path
from hashlib import sha256, file_digest
from zipfile import ZipFile

root=Path(__file__).resolve().parent
original=root.parent/'PukeyGoddess/Release/PukeyGoddess-0.3.1-ADV.zip'
dest=root/'BinDeck/Games/PUKEY'
dest.mkdir(parents=True,exist_ok=True)
with original.open('rb') as f:
    assert file_digest(f,'sha256').hexdigest()=='16c5f6389aa3e8a5889227ff5833cd49cd5e15841be522b01db716c744b6a502'
with ZipFile(original) as z:
    for base in ('art','events','surface','words','rooms','gallery','mix'):
        seq=0
        src,dst=sha256(),sha256()
        with z.open('Games/PGS/'+base+'.bin') as f:
            while block:=f.read(8*1024**2):
                src.update(block)
                name=f'{base[0].upper()}{seq:02}.BIN' if base in ('gallery','mix') else base.upper()+'.BIN'
                path=dest/name
                path.write_bytes(block)
                dst.update(path.read_bytes())
                seq+=1
        assert src.digest()==dst.digest()
        print(base,seq,src.hexdigest())
assert len(list(dest.iterdir()))==44
assert sum(p.stat().st_size for p in dest.iterdir())==325422924
