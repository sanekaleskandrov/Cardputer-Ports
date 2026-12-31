"""Godot PackedScene property reader for the supplied main.scn. No scripts run."""
from pack import Pack
import struct
import numpy as np


class Scene:
    def __init__(self, pack, filename='main'):
        self.data = d = pack.read(next(x for x in pack.entries if x.endswith('-'+filename+'.scn')))
        self.pos = d.index(b'\x03\0\0\0..\0')-4
        self.keys = [self.string() for _ in range(self.u32())]
        self.external=[(self.string(),self.string(),self.take('Q')[0]) for _ in range(self.u32())]
        self.resources=[(self.string(),self.take('Q')[0]) for _ in range(self.u32())]
        self.pos = d.rindex(b'names\0')+10
        self.names = [self.string() for _ in range(self.u32())]
        self.pos = d.rindex(b'variants\0')+13
        self.values = [self.value() for _ in range(self.u32())]
        self.pos = d.rindex(b'node_count\0')+15
        count = self.u32()
        self.pos = d.rindex(b'nodes\0')+14
        self.nodes=[]
        self.parents=[]
        for i in range(count):
            parent,owner,kind,name,instance,n=self.take('6I')
            self.parents.append(parent if parent<i else -1)
            props={}
            for _ in range(n):
                key,idx=self.take('II')
                props[self.names[key&0x3fffffff]]=self.values[idx]
            groups=self.u32()
            self.pos+=groups*4
            local=props.get('transform',np.eye(4))
            if not isinstance(local,np.ndarray): local=np.eye(4)
            world=self.nodes[parent][1]@local if parent<i else local
            self.nodes.append((self.names[name&0x3ffff],world,props))

    def take(self,fmt):
        val=struct.unpack_from('<'+fmt,self.data,self.pos)
        self.pos+=struct.calcsize('<'+fmt)
        return val
    def u32(self): return self.take('I')[0]
    def string(self):
        n=self.u32()
        data=self.data[self.pos:self.pos+n]
        self.pos+=n
        return data.rstrip(b'\0').decode()
    def value(self):
        t=self.u32()
        if t==1:return None
        if t in (2,3):return self.u32()
        if t in (5,44):return self.string()
        if t==17:
            m=np.eye(4)
            m[:3,:3]=np.array(self.take('9f')).reshape(3,3)
            m[:3,3]=self.take('3f')
            return m
        if t==41:return self.take('d')
        if t in (4,10,11,12,13,14,15,16,18,20,40,41,45,46,47,50,51):
            n={4:1,10:2,11:4,12:3,13:4,14:4,15:6,16:9,18:6,20:4,40:2,41:2,45:2,46:4,47:3,50:4,51:4}[t]
            return self.take(str(n)+'f')
        if t==22:
            a,b=self.take('HH')
            parts=[]
            for _ in range(a+(b&32767)):
                k=self.u32()
                if k>>31:
                    n=k&0x7fffffff
                    self.pos+=n
                    parts.append(self.data[self.pos-n:self.pos].rstrip(b'\0').decode())
                else:parts.append(self.keys[k])
            return '/'.join(parts[:a])+(':'+':'.join(parts[a:]) if b&32767 else '')
        if t==24:
            kind=self.u32()
            if kind==0:return None
            assert kind in (2,3)
            return self.u32()
        if t in (26,30):
            return [self.value() for _ in range((self.u32()&0x7fffffff)*(2 if t==26 else 1))]
        if t==34:return [self.string() for _ in range(self.u32())]
        if t==33:return self.take(str(self.u32())+'f')
        if t in (31,32,35,36,37,48,49):
            n=self.u32()*{31:1,32:4,33:4,35:12,36:16,37:8,48:8,49:8}[t]
            self.pos+=(n+3)&~3
            return None
        raise ValueError((t,self.pos,self.data[self.pos-24:self.pos+24]))

    def resource(self,index):
        self.pos=self.resources[index][1]
        self.string()
        return {self.keys[self.u32()]:self.value() for _ in range(self.u32())}

    def animations(self):
        for i,(name,_,p) in enumerate(self.nodes):
            if 'libraries' in p:
                lib=self.resource(p['libraries'][1])['_data']
                yield i,name,dict(zip(lib[::2],lib[1::2]))

    def cameras(self):
        token=struct.pack('<II',self.keys.index('socketName'),5)
        self.pos=0
        result={}
        while (k:=self.data.find(token,self.pos))>=0:
            self.pos=k+8
            name=self.string()
            result[name]=self.take('8x3f8x3f8xf')
        return result

if __name__=='__main__':
    scene=Scene(Pack())
    for i,(name,world,props) in enumerate(scene.nodes):
        if any(s in name.lower() for s in ('dealer head','hands on table','tabletop','shotgun parent','main camera','dealer mesh','shotgun mesh','shell location','health counter','item grid','backroom','dealer hands','dealer position','camera3d')):
            print(i,name,world[:3,3].round(2),np.linalg.norm(world[:3,:3],axis=0).round(2))
