"""Prepare one original RAM application with optional GitHub-hosted data."""
import argparse, hashlib, json, re, struct
from pathlib import Path

def digest(b):
    return hashlib.sha256(b).hexdigest()

def verify(b):
    if not (80 <= len(b) <= 0x5c000 and len(b)%16==0 and b[0]==233 and
            1<=b[1]<=16 and b[12:14]==b'\t\0' and b[23]==1 and
            hashlib.sha256(b[:-32]).digest()==b[-32:]):
        raise ValueError("invalid ESP32-S3 image")
    entry,=struct.unpack_from('<I',b,4)
    segments=[]
    cursor,checksum,code=24,239,False
    for _ in range(b[1]):
        a,size=struct.unpack_from('<II',b,cursor)
        cursor+=8
        if not size or (a|size)%4 or cursor+size>len(b)-33:
            raise ValueError("invalid segment")
        if 0x40374000<=a<a+size<=0x403cb700:
            code |= a<=entry<a+size
            a-=0x6f0000
        # BinDeck also accepts RTC RAM segments in ESP-IDF pure RAM images.
        elif not (0x3fc88000<=a<a+size<=0x3fcdb700 or
                  0x50000000<=a<a+size<=0x50002000):
            raise ValueError("not a BinDeck RAM app")
        if any(a<end and start<a+size for start,end in segments):
            raise ValueError("overlap")
        segments.append((a,a+size))
        for x in b[cursor:cursor+size]:checksum^=x
        cursor+=size
    if not code or entry%4 or not 33<=len(b)-cursor<=48 or checksum!=b[-33]:
        raise ValueError("entry/checksum")

def metadata(stem,title,revision):
    if not (isinstance(stem,str) and re.fullmatch(r'C[A-Z0-9]{7}',stem)
            and isinstance(title,str) and re.fullmatch(r'[A-Z0-9][A-Z0-9 .-]{0,23}',title)
            and type(revision) is int and 1<=revision<=99999999):
        raise ValueError("use C + 7 uppercase letters/digits, an uppercase title and a positive revision")

def data_name(s):
    return re.fullmatch(r'[A-Z0-9_-]{1,8}\.(BIN|DAT|MAP|TXT|GFX|LVL|PAK)',s)

def manifest(files):
    if len(files)>64:raise ValueError("max 64 data files")
    lines=[]
    for name,source in sorted(files.items()):
        # Official packs can span several hundred MiB. Hash one part at a time.
        size=source.stat().st_size if isinstance(source,Path) else len(source)
        if not data_name(name) or not 0<size<=64*1024**2:raise ValueError(name)
        b=source.read_bytes() if isinstance(source,Path) else source
        if len(b)!=size:raise ValueError(f'{name} changed during packaging')
        lines.append(f'{name}|{size}|{digest(b)}|G\n')
    return ''.join(lines).encode()

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stem')
    parser.add_argument('title')
    parser.add_argument('revision',type=int)
    args=parser.parse_args()
    metadata(**vars(args))
    store=Path(__file__).parent
    base=store/'v2'
    app=(base/(args.stem+'.BIN')).read_bytes()
    verify(app)
    files={p.name:p.read_bytes() for p in (base/args.stem).glob('*') if p.is_file()}
    pack=manifest(files)
    if sum(map(len,files.values()))>128*1024**2:raise ValueError("community data limit: 128 MiB")
    if pack:(base/(args.stem+'.TXT')).write_bytes(pack)
    doc=vars(args)|dict(app=digest(app),pack=digest(pack) if pack else '-')
    (store/'community.json').write_text(json.dumps(doc,indent=2)+'\n',encoding='ascii')
