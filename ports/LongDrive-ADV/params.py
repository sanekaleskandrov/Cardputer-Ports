"""Inspect numeric parameters and item references from the user's GDSC format 101."""
from resources import *
tokens='''_ @ id val < <= > >= == != and or not && || ! & | ~ ^ << >> + - * ** / % = += -= *= **= /= %= <<= >>= &= |= ^= if elif else for while break continue pass return match when as assert await breakpoint class class_name const enum extends func in is namespace preload self signal static super trait var void yield [ ] { } ( ) , ; . .. ... : $ -> _ nl ind ded PI TAU INF NAN'''.split()
def script(name):
    b=get('addons/tld_items/'+name+'.gdc')
    assert b[:8]==b'GDSCe\0\0\0'
    r=Reader(zstandard.ZstdDecompressor().decompress(b[12:])if any(b[8:12])else b[12:])
    a,n,l,t=r.unpack('4I')
    words=[bytes(k^182 for k in r.read(r.u()*4)).decode('utf-32le')for _ in range(a)]
    vals=[]
    for i in range(n):
        kind=r.u();big=kind>>16;kind&=255
        if not kind:v=None
        elif kind in (1,2,3):v=r.unpack(('d' if big else 'f')if kind==3 else 'q' if big else 'i')[0]
        elif kind in (4,21):
            v=r.text();r.read(-r.tell()%4)
        elif kind==22:
            m=(r.u()&0x7fffffff)+r.u();r.u()
            for j in range(m):v=r.text();r.read(-r.tell()%4)
        else:raise ValueError((kind,i))
        vals.append(repr(v))
    r.read(16*l)
    lines=collections.defaultdict(list)
    for i in range(t):
        k=r.read(1)[0];j=int.from_bytes(r.read(3),'little')if k&128 else 0;k&=127
        line=r.u()
        lines[line].append(words[j]if k in (1,2)else vals[j] if k==3 else tokens[k]if k<len(tokens)else '?')
    return {i:' '.join(w)for i,w in lines.items()}
if __name__=='__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    for name in sys.argv[1].split(','):
        for i,s in script(name).items():
            if len(sys.argv)<3 or re.search(sys.argv[2],s,re.I):print(i,s[:220])
