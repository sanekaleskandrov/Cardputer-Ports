"""Scan the supplied SCM using Sanny Builder's SA opcode metadata; preserve byte offsets."""
import json,struct,os,zipfile,sys,collections
from pathlib import Path
from urllib.request import urlopen
root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
db=tmp/'sa-commands.json'
if not db.exists():
    db.write_bytes(urlopen('https://raw.githubusercontent.com/sannybuilder/library/master/sa/sa.json',timeout=30).read())
ops={int(c['id'],16):c for c in json.loads(db.read_bytes())['extensions'][0]['commands']}
zipfile_in=os.environ.get('SA_ZIP') or next(Path('D:/Downloads').glob('*/GTA sa mega downgrade.zip'))
z=zipfile.ZipFile(zipfile_in)
def game(k):return z.read('GTA - San Andreas/'+k)
data=game('data/script/main.scm')
def section(i):
    p=0
    for _ in range(i):
        assert data[p:p+3]==b'\x02\x00\x01'
        p=struct.unpack_from('<I',data,p+3)[0]
    return p
names=section(1)+12
table=section(2)+8
main,maximum,count=struct.unpack_from('<IIH',data,table)
offsets=list(struct.unpack_from('<%dI'%count,data,table+16))+[len(data)]
start=section(6)
def label(x):
    if -390<x<0:return data[names-24*x:names-24*x+24].partition(b'\0')[0].decode('ascii','replace')
    return str(x)
def decode(p):
    word=struct.unpack_from('<H',data,p)[0];p+=2
    op=word&32767
    row=ops[op]
    args=[]
    if op==0x05b6:return p+128,word,row['name'],[]
    while len(args)<row['num_params'] or op in (0x4f,0x913):
        t=data[p];p+=1
        if t==0:break
        if t in (1,4,5,6):
            fmt={1:'i',4:'b',5:'h',6:'f'}[t]
            v=struct.unpack_from('<'+fmt,data,p)[0]
            p+=struct.calcsize(fmt)
        elif t in (2,3,10,11,16,17):
            v=('$' if t%2==0 else '@')+str(struct.unpack_from('<H',data,p)[0]);p+=2
        elif t in (7,8,12,13,18,19):
            v='['+data[p:p+6].hex()+']';p+=6
        elif t in (9,14,15):
            n=8 if t==9 else 16 if t==15 else data[p];p+=t==14
            v=data[p:p+n].partition(b'\0')[0].decode('latin1');p+=n
        else:raise ValueError((p,t,op))
        args.append(v)
    return p,word,row['name'],args
def listing(i):
    base,end=(start,main) if i<0 else (offsets[i],offsets[i+1])
    p=base
    while p+2<=end:
        at=p
        try:p,word,name,args=decode(p)
        except (ValueError,KeyError,IndexError,struct.error) as e:
            raise RuntimeError(i,at-base,at,str(e)) from e
        yield at if i<0 else at-base,word,name,args
if __name__=='__main__':
    for idx in map(int,sys.argv[1:]):
        dst=tmp/f'sa-{idx}.txt'
        with dst.open('w',encoding='utf8') as f:
            for pc,word,name,args in listing(idx):
                print(pc,'%04X'%word,name,*[round(x,3) if isinstance(x,float) else x for x in args],file=f)
        print(idx,dst)
