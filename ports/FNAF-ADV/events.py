"""Inspect mobile event groups and constants used in the native port."""
from ccn import *
def events(scene):
    v=frames[scene][0x333d];p=v.index(b'ERev')+12
    while p<len(v)-4:
        size,n,m,flags,line=struct.unpack_from('<hBBHH',v,p)
        if size>=0:break
        q=p+16;group=[]
        for i in range(n+m):
            s,t,op,k=struct.unpack_from('<HhhH',v,q)
            a=q+(16 if i<n else 14);args=[]
            for j in range(v[q+12]):
                l,id=struct.unpack_from('<HH',v,a);args.append((id,v[a+4:a+l]));a+=l
            assert s and a==q+s,(line,p,q,a,s)
            group.append((i<n,t,op,k,args));q+=s
        assert q==p-size
        yield line,p,flags,group
        p=q
def fmt(id,b):
    if id in (22,23) and len(b)>=16 and b[2:8]==b'\xff\xff\0\0\n\0':
        return ('=<>L>G'[word(b,0)] if word(b,0)<6 else '?')+str(struct.unpack_from('<i',b,8)[0])
    if id==2:return str(struct.unpack_from('<I',b)[0])+'ms'
    if id==6:return b[4:].decode('utf16','ignore').rstrip('\0')
    return str(id)+':'+b.hex()
if __name__=='__main__':
    for j in (3,4,5,6,7,8,14,19,20):
        with (work/f'e{j}.txt').open('w',encoding='utf8') as f:
            for l,p,flags,g in events(j):
                print(l,p,hex(flags),' '.join(('?' if test else '!')+str(k if t>=0 else t)+'.'+str(op)+'('+','.join(fmt(*a) for a in args)+')' for test,t,op,k,args in g),file=f)
