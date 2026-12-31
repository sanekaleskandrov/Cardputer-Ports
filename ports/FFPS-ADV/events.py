from source import *
def groups(scene):
    f=bytes(frames[scene][2].get(0x333d,b''))
    if b'ERev' not in f:return
    p=f.index(b'ERev')+12
    while p+16<=len(f):
        size,c,a,flags,line=unpack('hBBHH',f,p)
        if size>=0:break
        q=p+16;items=[]
        for j in range(c+a):
            n,t,op,o=unpack('HhhH',f,q)
            args=[];z=q+(16 if j<c else 14)
            for k in range(f[q+12]):
                l,id=unpack('HH',f,z)
                args.append((id,f[z+4:z+l]));z+=l
            assert n and z==q+n
            items.append((o^516 if t>=0 else t,op,args));q+=n
        assert q==p-size
        yield line,items[:c],items[c:]
        p=q
def fmt(id,b):
    if id in (22,23) and len(b)==16 and b[2:8]==b'\xff\xff\0\0\n\0':
        return ('=<>L>G'[u16(b)] if u16(b)<6 else '?')+str(unpack('i',b,8)[0])
    if id==2:return str(u32(b))+'ms'
    if id==6:return text(b[4:])
    if id==50:return 'v'+str(u16(b))
    if id==10:return 'anim'+str(u16(b))
    if id in (22,23) and len(b)>40:
        return str(id)+':'+str([unpack('i',q)[0]for q in re.findall(b'\\xff\\xff\\0\\0\\x0a\\0(....)',b,re.S)])
    return str(id)+':'+b.hex()
def desc(items):return ' '.join(str(o)+'.'+str(op)+'('+','.join(fmt(*a) for a in args)+')' for o,op,args in items)
if __name__=='__main__':
    for j in range(61):
        with (work/f'e{j}.txt').open('w',encoding='utf8') as f:
            for l,c,a in groups(j):print(l,desc(c),'->',desc(a),file=f)
