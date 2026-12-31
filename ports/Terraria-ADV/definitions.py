"""Convert the item definitions of the supplied 1.4.6.2.1 build to plain data.

Only the arithmetic of the defaults/recipe builders is evaluated in a virtual
ARM address space. There is no Android runtime or access to host services.
"""
import os,struct,json
from pathlib import Path
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE,UC_PROT_READ,UC_PROT_EXEC,UC_PROT_WRITE,UcError
from unicorn.arm64_const import UC_ARM64_REG_X0 as X,UC_ARM64_REG_SP as SP,UC_ARM64_REG_LR as LR,UC_ARM64_REG_PC as PC
from capstone import Cs,CS_ARCH_ARM64
work=Path(os.environ.get('TERRA_WORK','D:/GoldDeck-Work/terraria'))
meta=(work/'meta.dat').read_bytes()
sections=list(struct.iter_unpack('<II',meta[8:256]))
def field_name(i):
    p=sections[2][0]+struct.unpack_from('<I',meta,sections[11][0]+12*i)[0]
    return meta[p:meta.index(0,p)].decode()
def fields():
    a,n=sections[7]
    return {i:sections[8][0]+j for i,_,j in struct.iter_unpack('<iii',meta[a:a+n]) if j>=0}
defaults=fields()
def identifiers(start,count):
    return {struct.unpack_from('<h',meta,defaults[i])[0]:field_name(i) for i in range(start,start+count) if i in defaults}
itemNames=identifiers(23890,6244)
npcNames=identifiers(30822,762)
tileNames=identifiers(33858,754)
assert itemNames[4956]=='Zenith' and itemNames[1]=='IronPickaxe' and len(itemNames)==6244
def collect():
    code=(work/'logic.so').read_bytes()
    rel={k:v for k,t,v in struct.iter_unpack('<QQQ',code[0x34f10:0x34f10+5744520]) if t==1027}
    fn=lambda n:rel[0x3129438+8*n]
    assert fn(8082)==0xf15ca0 and fn(12798)==0x16347f0
    u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
    rw=UC_PROT_READ|UC_PROT_WRITE
    u.mem_map(0,0x3500000,rw)
    u.mem_map(0x4000000,0x300000,rw)
    u.mem_write(0x27f4000,code[0x27f4000:0x2a9c000])
    u.mem_write(0x3000000,code[0x2ffc000:0x3277348])
    obj,stat,ptr,rec,out,ins,stack=0x4000000,0x4010000,0x4020000,0x4030000,0x4040000,0x4050000,0x42ff000
    def put(at,value):u.mem_write(at,struct.pack('<Q',value))
    def get(at):return int.from_bytes(u.mem_read(at,4),'little',signed=True)
    for k,v in rel.items():
        if 0x30a0000<=k<0x30fc000:
            put(k,v)
            if 0x3100000<=v<0x3277000 and get(v)>=0:put(v,ptr)
    for page in [ptr,ptr+0x1000,stat]:
        u.mem_write(page,struct.pack('<Q',ptr)*512)
    put(ptr+0xb8,stat)
    for addr in [0x30a5a10,0x30e4b38,0x30b0a60,0x30e24c8,0x30d41b8,0x30f7860,0x30ee638]:
        put(rel[addr],ptr)
    def run(at,value=0,stop=0x3400000):
        u.reg_write(X,obj);u.reg_write(X+1,value);u.reg_write(X+2,0)
        u.reg_write(SP,stack);u.reg_write(LR,0x3400000)
        u.emu_start(at,stop,count=2000000)
        return u.reg_read(PC)==stop
    decode=Cs(CS_ARCH_ARM64,0)
    def routines(ranges,callbacks):
        # Map only these table builders. Out-of-scope library calls are
        # represented by empty local return stubs, never resolved on the host.
        ends=set()
        for start,end in ranges:
            data=code[start:end];u.mem_write(start,data)
            u.mem_protect(start&~4095,((end+4095)&~4095)-(start&~4095),UC_PROT_READ|UC_PROT_EXEC)
            for pc,_,op,v in decode.disasm_lite(data,start):
                if op in ('bl','b') and v.startswith('#0x'):
                    target=int(v[1:],0)
                    if not any(lo<=target<hi for lo,hi in ranges):ends.add(target)
        for p in ends|set(callbacks):
            u.mem_write(p,bytes.fromhex('c0035fd6'))
            u.mem_protect(p&~4095,4096,UC_PROT_READ|UC_PROT_EXEC)
        for p,cb in callbacks.items():u.hook_add(UC_HOOK_CODE,cb,begin=p,end=p)
    routines([(fn(8082),0xf4b32c),(0xf565a0,0xf57f84)],{})
    stats={}
    keys=['pick','axe','hammer','tile','wall','style','attack','health','magic','defense','head','body','legs','rarity','shot','ammo','uses','mana','price','buff','duration','mount','crit','speed','fish','bait']
    offsets=[96,100,104,112,116,120,124,132,136,172,176,180,184,224,240,248,256,272,280,292,296,300,324,84,48,52]
    failures=[]
    for i in range(1,6196):
        raw=bytearray(512)
        for off in (112,176,180,184,300):struct.pack_into('<i',raw,off,-1)
        struct.pack_into('<i',raw,68,i)
        u.mem_write(obj,bytes(raw))
        try:
            if not run(fn(8082 if i<=1000 else 8083 if i<=2001 else 8084 if i<=3000 else 8086 if i<=3989 else 8088),i):raise ValueError()
        except (UcError,ValueError):
            failures.append((i,hex(u.reg_read(PC))))
        raw=u.mem_read(obj,512)
        v={k:struct.unpack_from('<i',raw,off)[0] for k,off in zip(keys,offsets)}
        v.update(acc=raw[76],consumable=raw[141],melee=raw[337],spell=raw[338],ranged=raw[339],summon=raw[340])
        stats[i]={k:n for k,n in v.items() if n!=(-1 if k in ['tile','head','body','legs','mount'] else 0)}
    print('defaults',len(stats),'incomplete',len(failures),failures[:8])
    assert not failures
    (work/'stats.json').write_text(json.dumps(stats))
    recipes=[]
    put(stat+8,ptr);put(stat+16,rec);put(rec+16,out);put(rec+24,ins)
    for j in range(15):put(ins+32+8*j,out+(j+1)*512)
    def clear():
        u.mem_write(out,bytes(8192));u.mem_write(rec+32,b'\xff'*16+bytes(64))
    clear()
    def setitem(*_):
        addr=u.reg_read(X)
        if out<=addr<out+8192:
            put(addr+68,u.reg_read(X+1));put(addr+88,1)
    def add(*_):
        pairs=[(get(at+68),get(at+88))for at in range(out,out+8192,512)if get(at+68)]
        if len(pairs)>=2 and all(0<i<=6195 and 0<n<=9999 for i,n in pairs):
            recipes.append([get(rec+32),pairs])
        clear()
    def array(*_):
        n=u.reg_read(X+1)
        u.mem_write(0x4100000,bytes(4096));put(0x4100018,n);u.reg_write(X,0x4100000)
    def matrix(*_):
        sizes=u.reg_read(X+1);h=get(sizes);w=get(sizes+8)
        u.reg_write(X+1,h*w);array()
        put(0x4100010,0x4110000);put(0x4110000,h);put(0x4110010,w)
    def length(*_):u.reg_write(X,get(0x4110000))
    def init(*_):
        at=u.reg_read(X);n=get(at+24);ix=(u.reg_read(X+1)&0x1fffffff)>>1
        if n>512 or ix>=sections[22][1]//8:return
        group,index=struct.unpack_from('<ii',meta,sections[22][0]+8*ix)
        if group==6633:
            start=defaults[43196+index];u.mem_write(at+32,meta[start:start+4*n])
    def ingredients(*_):
        a=u.reg_read(X+1);n=get(a+24)
        for j in range(0,min(30,n),2):
            dest=out+(1+j//2)*512
            put(dest+68,get(a+32+4*j));put(dest+88,get(a+36+4*j) if n>1 else 1)
    callbacks={fn(8131):setitem,fn(12842):add,0x718164:array,0x71816c:matrix,0x23faafc:length,0x23074b8:init,fn(12840):ingredients}
    routines([(fn(12798),0x169f0bc),(fn(12803),fn(12840)),(fn(12804),fn(12838)),(fn(12841),fn(12841)+8)],callbacks)
    assert run(fn(12798),stop=0x169f0bc)
    assert len(recipes)==3280
    for station,pairs in list(recipes):
        i,n=pairs[0]
        if len(pairs)==2 and n in (2,4) and (stats[i].get('tile')==19 or stats[i].get('wall')):
            reverse=[station,[pairs[1],pairs[0]]]
            if reverse not in recipes:recipes.append(reverse)
    print('recipes',len(recipes),recipes[:3],recipes[-2:])
    (work/'recipes.json').write_text(json.dumps(recipes))
if __name__=='__main__':collect()
