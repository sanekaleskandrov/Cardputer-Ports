"""Compile the Russian event scripts to a paged dialogue graph for SD streaming."""
from assets import *

where={v.lower():i for i,v in enumerate(maps)}
where.update({k.lower():v for k,v in aliases.items()})
where.update(communitycenter=10,trailer_big=22,desertfestival=63,temp=2)
actorsByName={a:i for i,a in enumerate(actors)}
actorsByName['Leo']=29
actorNames=strings('Strings/NPCNames')
local=strings('Strings/Locations')
cs=strings('Strings/StringsFromCSFiles')
mail=strings('Data/Mail')
quests=strings('Data/Quests')
scripts=[]
for name in sorted(names):
    if not name.startswith('data/events/') or '.' in name or name.endswith('islandfarmhouse'):continue
    for k,v in strings(name).items():
        scripts.append((name[12:],k,v))
original=len(scripts)
for key,n in [('IslandNorth_Event_SafariManAppear',80001),('IslandHut_Event_ParrotBoyIntro',80002),
              ('IslandSecret_Event_BirdieIntro',80003),('IslandSecret_Event_BirdieFinished',80004)]:
    scripts.append(('islandnorth' if n==80001 else 'islandhut' if n==80002 else 'islandwest',str(n),local[key]))
def extra(n,zone,who,lines):
    scripts.append((zone,str(n),'/'.join(f'speak {who} "{s.replace("/"," ")}"'for s in lines)))
extra(80005,'farmhouse','Grandpa',[cs['GrandpaStory.cs.'+str(i)]for i in [12026,12029,12030,12031,12034,12035,12036,12040,12059,12051]])
extra(80006,'summit','Grandpa',['Когда-то я оставил тебе старую ферму. Теперь посмотри, как далеко ты дошел.',
    'Здесь, над долиной, видны все дороги, которыми ты прошел. И по ту сторону моря у тебя теперь тоже есть дом.',
    'Я горжусь тобой.','Конец истории. Жизнь в долине продолжается.'])
extra(80007,'farm','Grandpa',[local['Farm_GrandpaNote']])
extra(80008,'communitycenter','Junimo',['На полу лежит свиток. Знаки на нем невозможно разобрать. Кажется, из-за колонны кто-то наблюдает за тобой...'])
extra(80009,'sewer','Krobus',['Темный талисман? Я видел его в логове насекомых. Проход на северо-западе теперь открыт.'])
extra(80010,'witchswamp','Henchman',['Стоять! Мне велено никого не пускать.','Разве что... У тебя есть майонез пустоты? За него я готов отойти в сторонку.'])
extra(80011,'wizardhouse','Wizard',['Чернила снова у меня. В благодарность я открою тебе путь к магическим постройкам. Возвращайся, когда захочешь построить обелиск.'])
extra(80012,'islandfarmcave','Gourmand',[local['Gourmand_Intro']])
for i in range(3):extra(80013+i,'islandfarmcave','Gourmand',[local[f'Gourmand_Request_{i}'],local[f'Gourmand_Request_{i}_Success'],local['Gourmand_Reward']])
scripts.append(('islandfieldoffice','80016',local['IslandFieldOffice_Intro_Event']))
extra(80017,'boattunnel','Willy',[local['BoatTunnel_willyText_firstRide']])
extra(80018,'club','MrQi',['Туннель, вокзал, дом мэра, дракон... Тебя и правда не остановить. Добро пожаловать в мой клуб.'])
extra(80019,'skullcave','MrQi',['Сотый этаж! Я ждал тебя. За твою решимость прими молоко иридиевой змеи. Ты почувствуешь себя крепче.'])
for i in range(14):
    extra(80100+i,'islandhut','Leo',[strings('Characters/Dialogue/Leo'+('Mainland' if i>=7 else ''))['Mon Tue Wed Thu Fri Sat Sun'.split()[i%7]]])
for i,n in enumerate(['Kent','Krobus','Sandy','Dwarf']):
    lines=strings('Characters/Dialogue/'+n)
    extra(80120+i,'town',n,[lines.get('Introduction',next(iter(lines.values())))])
for i,n in enumerate(['Abigail','Caroline']):extra(80124+i,'seedshop',n,[quests[str(128+i)].split('/')[-1]])
engagement=strings('Data/EngagementDialogue')
for who in partners:
    n=actors[who]
    extra(80200+who,'farm',n,[engagement[n+'0'],engagement[n+'1'],strings('Strings/UI')['PlayerWeddingArranged']])
extra(80027,'town','Lewis',['Свадьба'])

roots={}
for i,(zone,k,v) in enumerate(scripts):
    key=k.split('/')[0]
    roots[zone,key]=i
    roots.setdefault(key,i)
def page(next=0,alt=0,op=0,who=255,arg=0,delta=0,body=b''):
    assert len(body)<180 and -128<=delta<=127
    pages.append([next,alt,op,who,arg,delta,body])
    return len(pages)-1
pages=[None]
def norm(t,female=False):
    t=t.replace('{0}','фермер').replace('{1}','Стардью').replace('{2}','фермер').replace('@','фермер').replace('%farm','Стардью')
    t=re.sub(r'\$\{([^}^]*)\^([^}]*)\}\$',r'\2' if female else r'\1',t)
    t=re.sub(r'\$[a-zA-Z0-9!]+|%[A-Za-z]+',' ',t)
    t=t.replace('^^',' ').replace('^',' ' if len(t)>400 else '^')
    return ' '.join(clean(' '.join(s.split('^')[-1 if female else 0] for s in t.split('#')).replace('\n',' ').replace('|',' ')).split())
def lines(t,who,nxt):
    emotes=re.findall(r'\$([hsula1-6])(?=#|$)',t)
    mood=' hsula'.find(emotes[-1]) if emotes else 0
    if mood<0:mood=int(emotes[-1])
    def wrap(txt):
        cursor=nxt
        chunks=textwrap.wrap(txt,26)
        for j in reversed(range(0,len(chunks),6)):
            cursor=page(cursor,who=who,arg=mood,body=b'\n'.join(lcd(s) for s in chunks[j:j+6]))
        return cursor
    a,b=norm(t),norm(t,True)
    return wrap(a) if a==b else page(wrap(a),wrap(b),7)
def choices(prompt,opts,who):
    assert 1<len(opts)<=10
    first=len(pages)
    for t,target,delta,flag in opts:
        body=b'\n'.join(lcd(s)for s in textwrap.wrap(norm(t) or '...',26))
        assert len(body)<180,(t,len(body))
        page(target,flag,2,who,0,delta,body)
    return lines(prompt,who,page(first,op=1,who=who,arg=len(opts)))
def dest(zone,key):
    return ('ref',roots.get((zone,key),roots[key]))
@lru_cache(None)
def replies(who):
    name='Characters/Dialogue/'+actors[who] if who<len(actors) else ''
    return strings(name) if name.lower()+'.ru-ru' in names else {}
def branch(key,on,next,kind=3):
    return page(next,on,kind,arg=key)
def script(zone,key,cmds,nxt=0):
    fork=1
    for j in range(len(cmds)-1,-1,-1):
        c=cmds[j].strip()
        if not c:continue
        token,_,raw=c.partition(' ');op=token.lower()
        if op=='end' and raw.startswith('dialogue'):
            op='speak';raw=raw.partition(' ')[2]
        if op in ('speak','textabovehead','message','splitspeak'):
            actor,_,t=raw.partition(' ') if op!='message' else ('','','')
            who=actorsByName.get(actor,255)
            t=(raw if op=='message' else t).strip('" ')
            if '$q ' in t and '#$r ' in t:
                q,*ans=t.split('#$r ');q=q.split('$q ')[-1].partition('#')[2]
                opts=[]
                for a in ans:
                    hdr,_,ansText=a.partition('#');params=hdr.split()
                    flag=int(params[0]);points=int(params[1]);reply=replies(who).get(params[2],'')
                    target=lines(reply,who,nxt)
                    opts.append((ansText,target,max(-60,min(60,round(points/25))),max(0,flag)))
                nxt=choices(q,opts,who)
            elif t.startswith('$y '):
                q,*o=t[3:].strip("'").split('_')
                nxt=choices(q,[(s,lines(a,who,nxt),0,0)for s,a in zip(o[::2],o[1::2])],who)
            elif t.startswith('$p '):
                for section in reversed(t.split('|')):
                    if section.startswith('$p '):
                        cond,_,body=section.partition('#')
                        nxt=page(nxt,lines(body,who,tail),4,arg=int(cond.split()[1]))
                    else:tail=nxt;nxt=lines(section,who,nxt)
            elif op=='splitspeak':
                tail=nxt
                for a,s in reversed(list(enumerate(t.split('~')))):nxt=branch(a,lines(s,who,tail),nxt)
            else:nxt=lines(t,who,nxt)
        elif op=='quickquestion':
            q,*responses=raw.split('(break)');q,*o=q.split('#')
            opts=[(s,script(zone,key,a.split('\\'),nxt),0,0) for s,a in zip(o,responses)]
            if len(opts)>1:nxt=choices(q,opts,255)
        elif op=='question':
            tag,_,q=raw.partition(' ');prompt,*o=q.strip('" ').split('#')
            opts=[(s,dest(zone,['warrior','healer'][i]) if tag=='chooseCharacter' and i<2 else nxt,0,0)for i,s in enumerate(o)]
            if tag=='haleyDarkRoom':opts=[(s,dest('temp',['decorate','leave'][i]) if i<2 else nxt,0,0)for i,s in enumerate(o)]
            nxt=choices(prompt,opts,255)
        elif op=='switchevent':nxt=dest(zone,raw.strip())
        elif op=='fork':
            parts=raw.split()
            if zone=='haleyhouse' and key=='15' and parts==['leave']:continue
            if parts[0]=='gotBirdieReward':continue # single payment enforced by the quest state
            target=dest(zone,parts[-1])
            if len(parts)>1:
                val={'LeahInternet':60001,'LeahArtShowSuggestion':60002,'choseWizard':60003,'choseWarrior':60004,'958699':60005,'958700':60006}[parts[0]]
                nxt=page(nxt,target,4,arg=val)
            else:
                q=next((x for x in reversed(cmds[:j]) if x.startswith('question ') or '$q ' in x),'')
                m=re.search(r'question fork(\d+)',q)
                fork=int(m[1])if m else {'toldTruth':0,'haleyWontDoIt':0,'creepySexualPass':1,'eventEnd':1,'angry':1,'leave':0,'DadWeird':1,'BadAnswer':1}.get(parts[0],1)
                nxt=branch(fork,target,nxt)
        elif op=='addmailreceived' and raw in ['LeahInternet','LeahArtShowSuggestion','choseWizard','choseWarrior','gaveAlexMoney']:
            nxt=page(nxt,op=5,arg=60007 if raw=='gaveAlexMoney' else 60001+['LeahInternet','LeahArtShowSuggestion','choseWizard','choseWarrior'].index(raw))
        elif op=='cutscene' and raw=='bandFork':
            for i,k in enumerate(['poppy','heavy','techno','honkytonk']):nxt=page(nxt,dest('temp',k),4,arg=76+i)
        elif op=='cutscene' and raw=='marucomet':
            for i in reversed(range(1,6)):nxt=lines(strings('Strings/Events')[f'Maru_comet{i}'],18,nxt)
        elif op in ('grandpaevaluation','grandpaevaluation2'):
            tail=page(nxt,op=6,who=30)
            for score in range(1,5):
                result=cs['Event.cs.'+str((1314 if op=='grandpaevaluation' else 1305)+score)]
                nxt=page(nxt,lines(result,30,tail),8,arg=score)
    return nxt
def number(key):
    if key=='958699':return 60005
    if key=='958700':return 60006
    return int(key)
eventIDs={'missingBundleComplete':80020,'IslandDepart':80021,'prizeTicketIntro':80022}
notes={'missingBundleComplete':'Последний джунимо забирает недостающий набор. На месте магазина скоро откроется кинотеатр.',
    'IslandDepart':'Лодка отходит от причала. Впереди долина Стардью.','520702':'Черная тень убегает в сторону города. Куда ведут следы на снегу?',
    '2146991':'На алтаре дедушки загораются свечи.','7771191':'Кробус наблюдает за морским чудовищем при свете луны.',
    'pennyHeartbroken':'Пенни молча отворачивается.','PlayerKilled':'Ты теряешь сознание и часть денег.'}
events=[];offsets=[]
wedding=xnb('data/weddings');wedding.read(6);assert wedding.string()=='default';wedding.byte()
weddingIDs=set(re.findall(r'Utility.cs.(\d+)',wedding.string()))
ceremonies=[]
for female in (False,True):
    for who in partners:
        wife=who in [0,6,10,14,18,20]
        phrase=5375 if female and wife else 5377 if female else 5373 if wife else 5371
        cursor=0
        for n in reversed([5369 if female else 5367,5370,phrase,5379,5381,5383]):
            assert str(n) in weddingIDs
            text=cs['Utility.cs.'+str(n)].replace('%spouse',actorNames[actors[who]]).replace('{1}, день {0}...','')
            cursor=lines(text,15 if n<5381 else 255,cursor)
        ceremonies.append(cursor)
for i,(zone,k,v) in enumerate(scripts):
    key,*rules=k.split('/')
    if key=='PlayerKilled':
        v=v.replace('speak {0} {1}', 'speak Willy "Я нашел тебя на берегу. Не рискуй так больше!"' if zone=='islandsouth' else 'speak Marlon "Тебя нашли в глубине шахты. В следующий раз будь осторожнее."')
    if key=='44':
        # Sam's concert checks a second answer from his regular Wednesday dialogue.
        subject=replies(23)['Wed'].replace('19/20','19')
        v+=f'/speak Sam "{subject}"'
    start=script(zone,key,v.split('/'))
    if key=='80005':
        female=0
        for j in reversed([12028,12029,12030,12031,12034,12035,12038,12040,12059,12055]):
            female=lines(cs['GrandpaStory.cs.'+str(j)],30,female)
        start=page(start,female,7)
    if key=='80027':start=ceremonies[0]
    if not start:start=lines(notes.get(key,'...'),255,0)
    offsets.append(start)
    if key=='PlayerKilled':n=80023+['desertfestival','hospital','islandsouth','mine'].index(zone)
    elif key.isdigit() or key in eventIDs:n=int(key) if key.isdigit() else eventIDs[key]
    else:continue
    day,begin,end,mask,weather,spouse,week,amount=1,0,1560,15,0,255,127,0
    friends=[];deps=[];exclude=[]
    for rule in rules:
        code,*a=rule.split()
        if code=='t':begin,end=[int(v)//100*60+int(v)%100 for v in a]
        if code=='f':friends.append((actorsByName[a[0]],int(a[1])//25))
        if code=='O':spouse=actorsByName[a[0]]
        if code in ('e','k') and a[0] in roots:(deps if code=='e' else exclude).append(int(a[0]))
        if code=='w':weather=1 if a[0]=='sunny' else 2
        if code=='z':mask&=~(1<<['spring','summer','fall','winter'].index(a[0]))
        if code=='d':
            for s in a:week&=~(1<<'Mon Tue Wed Thu Fri Sat Sun'.split().index(s))
        if code=='j':day=int(a[0])+1
        if code=='y':day=1+(int(a[0])-1)*112
        if code in ('M','m'):amount=int(a[0])
    if n==739330:day=2
    if n==6497428:deps.append(6497421)
    if n==2146991:deps.append(558291)
    if n==100:day=113
    if n==719926:friends.append((2,20))
    if n==611173 and 'o Penny' not in rules:spouse=20
    if n in (558292,60367) or (80001<=n<=80230 and n!=80022):day=65535
    events.append((n,start,where[zone],day,begin,end,mask,weather,week,spouse,amount,friends,deps,exclude))
def pc(ref):
    return pc(offsets[ref[1]]) if isinstance(ref,tuple)else ref
def serialize(v):
    nxt,alt,op,who,arg,delta,body=v
    if op==2:arg=number(str(alt));alt=0
    return struct.pack('<HHBBIbB180s',pc(nxt),pc(alt),op,who,arg,delta,0,body)
evmap={e[0]:i+1 for i,e in enumerate(events)}
def event(e):
    n,start,z,d,b,end,mask,w,week,spouse,money,friends,deps,ex=e
    assert len(friends)<=6 and len(deps)<=6 and len(ex)<=2,(n,friends,deps,ex)
    return struct.pack('<IHHHHBBBBBH12s6s2s',n,pc(start),d,b,end,z,mask,w,week,spouse,money,
        bytes(sum((list(v)for v in friends),[])),bytes(evmap[v]for v in deps),bytes(evmap[v]for v in ex)).ljust(40,b'\0')
records=b''.join(event(e) for e in events)
assert len(events)<256
# All source fragments, including named branches, must be reachable and terminate.
def links(i):
    a,b,op,who,arg,d,body=pages[i]
    if op==1:return range(a,a+arg)
    return [pc(a),pc(b)] if op in (3,4,7,8) else [pc(a)]
visiting=set();checked={0}
def visit(i):
    if i in checked:return
    assert 0<i<len(pages) and i not in visiting,i
    visiting.add(i)
    for t in links(i):visit(t)
    visiting.remove(i);checked.add(i)
for e in events:visit(pc(e[1]))
for i in ceremonies:visit(i)
assert all(pc(i) in checked for i in offsets)
letters=[]
for k,v in mail.items():
    m=re.fullmatch('(spring|summer|fall|winter)_(\\d+)(?:_(\\d+))?',k)
    if not m and k not in ['wizardJunimoNote','willyBackRoomInvitation','willyHours','ccBulletinThankYou','guildQuest','skullCave','pennySpa','abbySpiritBoard','elliottReading','harveyBalloon','samMessage','joshMessage','afterSamShow','afterArtShow','CarolineTea','georgeGifts','linusTrashCleanup','gusGiantOmelet','emilyStones','pamNewChannel','pierreBackpack','landslideDone','Bouquet','SeaAmulet']:continue
    day=(int(m[3]or 1)-1)*112+['spring','summer','fall','winter'].index(m[1])*28+int(m[2]) if m else 0
    txt,_,title=v.partition('[#]')
    txt=re.sub('%item.*?%%','',txt).replace('^',' ')
    q=re.search(r'quest (\d+)',v)
    start=lines(txt,255,0)
    if start:letters.append((k,day,start,int(q[1]) if q else 0,title))
qdata=bytearray()
assert list(map(int,quests))==[*range(1,32),*range(100,135)]
for k,v in quests.items():
    a=v.split('/');n=int(k);title=a[1];t=a[2]+' '+a[3];target=255;reward=int(a[6])
    if n in (128,129):title='Резное ожерелье';t='Верните ожерелье Эбигейл или Кэролайн.'
    if a[0] in ('ItemDelivery','LostItem'):target=actorsByName.get(a[4].split()[0],255)
    qdata.extend(struct.pack('<HHHBB32s',n,lines(t.replace('^',' '),255,0),reward,target,0,lcd(title)[:31]))
ldata=bytearray()
for k,d,start,q,title in letters:
    ldata.extend(struct.pack('<HHB35s',d,start,q,lcd(title or 'Почта')[:34]))
assert len(letters)<=64
out=struct.pack('<4sHHH','SDV2'.encode(),len(events),len(quests),len(letters)).ljust(512,b'\0')+records+qdata+ldata
out=out.ljust((len(out)+511)//512*512,b'\0')
base=len(out)
out+=bytes(192)+b''.join(serialize(p)for p in pages[1:])
(sd/'story.bin').write_bytes(out)
flags=sorted({p[4] for p in pages[1:] if p[2] in (4,5)}|{number(str(p[1]))for p in pages[1:] if p[2]==2})
assert {p[4]for p in pages[1:]if p[2]==4}<=({p[4]for p in pages[1:]if p[2]==5}|{number(str(p[1]))for p in pages[1:]if p[2]==2})
assert len(flags)<=128
(root/'events.inc').write_text(f'constexpr int eventTotal={len(events)},questTotal={len(quests)},letterTotal={len(letters)},pageBase={base},pageTotal={len(pages)};\n'+
    'constexpr u32 answerIDs[]={'+','.join(map(str,flags))+'};\n'+
    'enum LetterID{'+','.join('mail_'+k+'='+str(i)for i,(k,*_)in enumerate(letters))+'};\n'+
    'constexpr u32 eventIDs[]={'+','.join(str(e[0])for e in events)+'};\n'+
    'constexpr u8 eventZones[]={'+','.join(str(e[2])for e in events)+'};\n'+
    'constexpr u8 partners[]={'+','.join(map(str,partners))+'};\n'+
    'constexpr u16 weddingPC[]={'+','.join(map(str,ceremonies))+'};\n')
print('scripts',original,'events',len(events),'pages',len(pages)-1,'questions',sum(p[2]==1 for p in pages[1:]),'letters',len(letters),'quests',len(quests))
