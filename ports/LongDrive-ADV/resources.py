"""Godot format 6: binary resource tables and scene nodes used by the converter."""
from content import *
import zstandard
import numpy as np
from functools import lru_cache

def plain(b):
    if b[:4]==b'RSRC':return b
    assert b[:4]==b'RSCC'
    mode,n,total=struct.unpack_from('<3I',b,4)
    assert mode==2
    count=1+total//n;at=16+count*4
    out=bytearray();z=zstandard.ZstdDecompressor()
    for size, in struct.iter_unpack('<I',b[16:at]):
        if size:out.extend(z.decompress(b[at:at+size],max_output_size=n))
        at+=size
    assert len(out)==total
    return out

class Reader(io.BytesIO):
    def unpack(self,s):return struct.unpack('<'+s,self.read(struct.calcsize('<'+s)))
    def u(self):return self.unpack('I')[0]
    def text(self,n=None):return self.read(self.u() if n==None else n).rstrip(b'\0').decode()
    def string(self):
        i=self.u()
        return self.text(i&0x7fffffff) if i>>31 else self.keys[i]
    def val(self):
        t=self.u()
        if t==1:return None
        if t==2:return bool(self.u())
        if t in (3,4,40,41):return self.unpack({3:'i',4:'f',40:'q',41:'d'}[t])[0]
        if t in (5,44):return self.text()
        if t in (10,11,12,13,14,15,16,17,18,20,50,51):
            return self.unpack(str({10:2,11:4,12:3,13:4,14:4,15:6,16:9,17:12,18:6,20:4,50:4,51:16}[t])+'f')
        if t in (45,46,47,52):return self.unpack({45:'2i',46:'4i',47:'3i',52:'4i'}[t])
        if t==22:
            a,b=self.unpack('HH')
            return '/'.join(self.string()for i in range(a+(b&32767)))
        if t==24:
            kind=self.u()
            if not kind:return None
            i=self.u()
            return self.ext[i] if kind==3 else self.refs[i]
        if t==26:return {self.val():self.val()for _ in range(self.u()&0x7fffffff)}
        if t==30:return [self.val()for _ in range(self.u()&0x7fffffff)]
        if t==31:
            n=self.u();b=self.read(n);self.read(-n%4);return b
        if t==34:return [self.text()for _ in range(self.u())]
        if t in (32,33,35,36,37,48,49,53):
            dt={32:'i',48:'q',49:'d'}.get(t,'f')
            n=self.u()*{35:3,36:4,37:2,53:4}.get(t,1)
            return np.frombuffer(self.read(n*struct.calcsize(dt)),dt)
        raise ValueError((t,self.tell(),self.read(32)))
    def load(self):
        self.seek(4 if self.read(4)==b'RSRC' else 0)
        assert self.unpack('5I')[:3]==(0,0,4)
        self.kind=self.text()
        self.read(8);flags=self.u();self.read(8)
        if flags&8:self.text()
        self.read(44)
        self.keys=[self.text() for _ in range(self.u())]
        self.ext=[]
        for i in range(self.u()):
            typ=self.text();self.ext.append(self.text().removeprefix('res://'))
            if flags&2:self.read(8)
        self.internal=[(self.text(),self.unpack('Q')[0])for _ in range(self.u())]
        self.refs=[{}for _ in self.internal]
        for i,(name,offset)in enumerate(self.internal):
            self.seek(offset);a=self.refs[i];a['type']=self.text()
            for _ in range(self.u()):
                key=self.string();a[key]=self.val()
        return self.refs[-1]

def path(k):
    if k+'.remap' in files:k+='.remap'
    if k.endswith('.remap'):k=get(k).decode().split('res://')[1].split('"')[0]
    return k
def resource(k):return Reader(plain(get(path(k)))).load()
def scene(k):
    d=resource(k)['_bundled'];names=d['names'];values=d['variants'];v=iter(map(int,d['nodes']))
    out=[]
    for _ in range(d['node_count']):
        parent,owner,kind,name,inst=[next(v)for i in range(5)]
        p={names[next(v)]:values[next(v)]for i in range(next(v))}
        for i in range(next(v)):next(v)
        out.append((parent,names[name&0x3ffff],values[inst] if inst>=0 and inst<len(values) else None,p))
    return out
if __name__=='__main__':
    for k in sys.argv[1:]:
        r=Reader(plain(get(path(one(k)))))
        a=r.load();print(r.kind,len(r.refs),list(a),r.ext[:4])
        if '_surfaces'in a:
            for v in a['_surfaces'][:2]:print([(n,len(x) if type(x)in [bytes,list,dict] else str(x)[:78])for n,x in v.items()])
        if '_bundled'in a:print(a['_bundled']['names'][:12],a['_bundled']['node_count'])
