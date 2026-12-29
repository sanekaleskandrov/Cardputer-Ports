"""Index public, opt-in games. Never check out or execute a fork's contents."""
import json, os, re, urllib.error, urllib.parse, urllib.request
from pathlib import Path
from pack import metadata, verify, digest, data_name

origin='sanekaleskandrov/Cardputer-Ports'
base=Path(__file__).parent/'v2'

def api(route):
    headers={'User-Agent':'DeckDuo-Index'}
    if os.getenv('GH_TOKEN'):headers['Authorization']='Bearer '+os.environ['GH_TOKEN']
    req=urllib.request.Request('https://api.github.com/repos/'+route,headers=headers)
    with urllib.request.urlopen(req,timeout=20) as res:return json.load(res)

def raw(source,path,limit):
    url=f'https://raw.githubusercontent.com/{source}/store/{path}'
    with urllib.request.urlopen(url,timeout=25) as f:
        b=f.read(limit+1)
        if len(b)>limit:raise ValueError("too large")
        return b

def inspect(source):
    d=json.loads(raw(source,'community.json',1024))
    name,title,rev=d['stem'],d['title'],d['revision']
    metadata(name,title,rev)
    app=raw(source,'v2/'+name+'.BIN',0x5c000)
    verify(app)
    if digest(app)!=d['app']:raise ValueError("app hash")
    total=0
    names=set()
    if d['pack']!='-':
        pack=raw(source,'v2/'+name+'.TXT',8192)
        if not pack or digest(pack)!=d['pack']:raise ValueError("pack hash")
        for line in pack.decode('ascii').splitlines():
            path,size,sha,mode=line.split('|')
            if not data_name(path) or path in names or mode!='G' or len(names)>=64:
                raise ValueError("bad pack path")
            names.add(path)
            n=int(size)
            total+=n
            if not 0<n<=64*1024**2 or total>128*1024**2:raise ValueError("size")
            data=raw(source,f'v2/{name}/{path}',n)
            if len(data)!=n or digest(data)!=sha:raise ValueError("data hash")
    return '|'.join([name,title,str(rev),str(len(app)),digest(app),name if total else '-',
                     str(total),d['pack'],'-',source])

def collect():
    rows={}
    previous={}
    for row in (base/'forks.txt').read_text('ascii').splitlines()[1:]:
        fields=row.split('|')
        previous[fields[-1].rsplit('/',1)[0]]=row
    blocked={row.split('|')[0] for row in (base/'index.txt').read_text('ascii').splitlines()[1:]}
    page=1
    while True:
        forks=api(f'{origin}/forks?sort=oldest&per_page=100&page={page}')
        for fork in forks:
            repo=fork['full_name']
            if (not re.fullmatch(r'[A-Za-z0-9-]{1,39}/[A-Za-z0-9_.-]{1,100}',repo)
                or fork['private'] or fork['disabled']):continue
            old=previous.get(repo)
            try:
                branch=urllib.parse.quote(fork['default_branch'],safe='')
                sha=api(f'{repo}/commits/{branch}')['sha']
                if not re.fullmatch('[a-f0-9]{40}',sha):continue
                source=f'{repo}/{sha}'
                row=old if old and old.endswith('|'+source) else inspect(source)
                if old and int(row.split('|')[2])<=int(old.split('|')[2]):row=old
            except urllib.error.HTTPError as e:
                if e.code==404:continue
                raise
            except (ValueError,TypeError,KeyError,IndexError,OverflowError,RecursionError):
                print('Skipped invalid package in',repo)
                if not old:continue
                row=old
            stem=row.split('|')[0]
            if stem not in blocked:rows.setdefault(stem,row)
        if len(forks)<100:break
        page+=1
    return 'DECK2\n'+''.join(row+'\n' for row in rows.values())

if __name__=='__main__':
    result=collect()
    (base/'forks.txt').write_bytes(result.encode('ascii'))
    print('Community games:',result.count('\n')-1)
