"""Compile script trees to linked instructions. All indices are local to this APK."""
from media import *
import unicodedata
scripts={e['name']:e for e in data('scripts')['scripts']}
rules=data('rules')
scene=data('scene')
animations=data('anims')
local=[]
for lang in ('ru','en'):
    t=data('text_'+lang)
    local.append(dict(zip(t['k'],t['v'])))
keys=list(local[0])
def textid(k):return keys.index(k)+1 if k in keys else 0
def snd(n):return sounds.index(n)+1 if n in sounds else 0
def img(n):return names.index(n)+1 if n in names else 0
def movieid(n):return img('movie_'+n)
def encoded(s):
    s=unicodedata.normalize('NFKC',s).upper().replace('Ё','Е').replace('—','-').replace('…','...').replace('’',"'").replace('█','?')
    s=re.sub('<[^>]*>','',s)
    s=' '.join(s.split())
    return bytes(128+ord(c)-1040 if 'А'<=c<='Я' else ord(c) if ord(c)<128 else 32 for c in s).strip()
credits=[]
for row in animations['rolls'][0]['lines']:
    kind,value=row.split('|',1)
    if kind=='Space':continue
    for line in textwrap.wrap(' '.join(value.split()),35):
        k='CREDIT_'+str(len(credits));credits.append(k)
        for loc in local:loc[k]=line
keys+=credits
with (dest/'words.bin').open('wb') as f:
    for loc in local:
        for k in ['']+keys:
            s=encoded(loc.get(k,''))
            assert len(s)<384,(k,len(s))
            f.write(s.ljust(384,b'\0'))

anim={a['name']:a['movie'] for a in animations['anims']}
for row in animations['rows']:anim.setdefault(row['tag'],anim.get(row['anim'],''))
code=[[0]*8]
def emit(*a):
    assert len(a)<=8
    code.append(list(a)+[0]*(8-len(a)))
    return len(code)-1
cond=sorted({n['t'][1:] for s in scripts.values() for n in s['nodes'] if n['t'].startswith('?')})
ops=['End','Say','Choice','Picture','Film','Pose','Music','FX','Jump','Call','Branch','Random','Pause','Final','Duel','Drink','Glass','Atmosphere','Advance','Room','Memo','Item','Roll','WaitFilm','Clear','Belt','Achievement']
ops+=['EnterRoom','Painting','Rabbit','Documents','Morning','Stairs','Hands','Camera']
def op(name,*args):return emit(ops.index(name),*args)
def ref(n):return list(scripts).index(n)
labels={};fix=[]
def compile_script(name,script):
    ns=script['nodes']
    def seq(ids,tail):
        for i in reversed(ids):
            n=ns[i];t=n['t'];s=n['s'];v=int(n['n']);l=n['l']
            if t=='Switch':
                end=tail
                for j in reversed(n['k']):tail=branch(ns[j],end,tail)
            elif t=='If':tail=branch(n,tail,seq(n['e'],tail))
            elif t=='Random':
                entries=[(round(ns[j]['n']*100),seq(ns[j]['k'],tail)) for j in n['k']]
                at=len(code)
                for w,ptr in entries:emit(w,ptr)
                tail=op('Random',at,len(entries),sum(w for w,_ in entries))
            elif t=='Label':labels[name,s]=tail
            elif t=='Jump':tail=op('Jump',0);fix.append((tail,name,s))
            elif t=='RunScript':
                if s.startswith('CS_Comic_'):
                    if s=='CS_Comic_Exit':tail=op('Clear',tail)
                elif s in scripts:tail=op('Call',tail,ref(s))
            elif t in ('Dialogue','VoiceSyncDialogue','DialogueNoVoice') and textid(s):tail=op('Say',tail,textid(s),snd(n['s2']))
            elif t=='PlayStaffRoll':tail=op('Roll',tail)
            elif t=='ShowTutorial' and textid(n['s2']):tail=op('Belt',tail,textid(n['s2']))
            elif t=='MarkTipAcquired':tail=op('Memo',tail,15 if s=='LustSoul' else 9)
            elif t=='SetPlayerInFamRoom':tail=op('EnterRoom',tail,int(n['b']))
            elif t=='MarkPaintingSeen':tail=op('Painting',tail,['FamRoomPainting','ToiletPainting','BarPainting'].index(s)+1)
            elif t=='ShowRabbitMemo':tail=op('Rabbit',tail)
            elif t=='SetFamRoomDocumentsRead':tail=op('Documents',tail)
            elif t=='ClearFamRoomMorningTalk':tail=op('Morning',tail)
            elif t in ('WaitChoice','WaitChoiceWithHelp'):
                assert all(map(textid,l)),l
                tail=op('Choice',tail,*map(textid,l))
            elif t in ('ChangeComicImage','ShowScreenImage') and s!='*movie':tail=op('Picture',tail,img(s))
            elif t in ('PlayMovie','PlayFullscreenMovie','PlaySkillMovie') and movieid(s):
                if s=='t_prerender_toilet_stairs':tail=op('Stairs',tail)
                tail=op('Film',tail,movieid(s))
            elif t in ('HideFullscreenMovie','HideScreenImage'):
                tail=op('Clear',tail)
                if t=='HideScreenImage':tail=op('Pause',tail)
            elif t in ('PlayFamAnim','PlaySearchFamAnim','PlayFamAnimNoVoice','PlayFamAnimKeepCamera'):
                tail=op('Pose',tail,movieid(anim.get(s,'')) or movieid('t_fam_standby_a_typea_02'))
            elif t=='PlayPlayerAnim' and s in ('cheer','drink'):
                tail=op('Hands',tail,1 if s=='cheer' else 2,v)
            elif t in ('SetCameraOffset','ResetCameraOffset'):
                offsets=n['v'] or [0]*3
                tail=op('Camera',tail,round(n['n']*100),*(round(x)+512 for x in offsets[:3]))
            elif t=='PlayBGM' and snd(s):tail=op('Music',tail,snd(s))
            elif t=='PlaySE' and snd(s):tail=op('FX',tail,snd(s))
            elif t=='WaitNext':tail=op('Pause',tail)
            elif t=='WaitFullscreenMovie':tail=op('WaitFilm',tail)
            elif t=='WaitSelectGlass':tail=op('Glass',tail,int(name=='CS_EVENT_230_00'))
            elif t=='ShowEnding':tail=op('Final',tail,int(s[-3:])//10)
            elif t=='StartMainGame' and not name.startswith('CS_EVENT_000'):tail=op('Duel',tail)
            elif t=='UseBarDrink':tail=op('Drink',tail)
            elif t=='SetChallengeBGMLevel':tail=op('Atmosphere',tail,v)
            elif t=='ApproveLevelAdvance':tail=op('Advance',tail,0)
            elif t.startswith('AdvanceChallenge'):tail=op('Advance',tail,v)
            elif t=='SetFamInRoom':tail=op('Room',tail,int(n['b']))
            elif t=='ShowItemGet':tail=op('Item',tail,textid(s),0,textid(s[:-1]+'1'))
            elif t=='ShowBlackBelt' and textid(s):tail=op('Belt',tail,textid(s))
            elif t=='Achievement' and s.startswith('TROPHY_'):tail=op('Achievement',tail,int(s[-2:]))
        return tail
    def branch(n,yes,no):
        ptr=seq(n['k'],yes)
        for j in reversed(n['c']):
            a=ns[j];s=a['s'];v=int(a['n'])
            if s.startswith('KEY_'):v=['KEY_SILVER','KEY_GOLD','KEY_GODDESS_FRAGMENT'].index(s)
            if a['t']=='?TipAcquired':v=15 if s=='LustSoul' else 1
            ptr=op('Branch',ptr,no,cond.index(a['t'][1:]),v,int(a['b']),['Equal','GreaterOrEqual','LessOrEqual'].index(a['op']),int(s=='TrickRank'))
        return ptr
    return seq(script['root'],0)
starts=[compile_script(n,s) for n,s in scripts.items()]
for k,n,s in fix:code[k][1]=labels[n,s]
with (dest/'events.bin').open('wb') as f:
    for row in code:f.write(struct.pack('<8H',*row))

def array(f,name,a):
    arr=np.asarray(a,dtype=int)
    dims=''.join(f'[{i}]' for i in arr.shape)
    assert arr.max()<=32767 and arr.min()>=-32768
    f.write('constexpr int16_t '+name+dims+'='+str(arr.tolist()).replace('[','{').replace(']','}')+';\n')
with (root/'story.inc').open('w',encoding='utf8') as f:
    header(f,'Word',['empty']+keys);header(f,'Script',list(scripts));header(f,'Test',cond);header(f,'Op',ops)
    array(f,'entryPoint',starts)
    array(f,'players',[[p[k] for k in ('xp','xpHard','alcoholMax','handLimit','startCards','lp')] for p in rules['players']])
    array(f,'levels',[l['famMax'] for l in rules['levels'][:4]])
    array(f,'challengeHP',rules['levels'][4]['famMax'])
    array(f,'challengeTable',rules['levels'][4]['tableLevel'])
    array(f,'musicTable',[[snd(l['searchBgm'])]+[snd(t['clip']) for t in l['bgm']]+[t['minAlcohol'] for t in l['bgm'][1:]] for l in rules['levels']])
    array(f,'rerollPrice',[l['rerollCost'] for l in rules['levels']])
    array(f,'comboChance',[round(l['comboChance']*100) for l in rules['levels']])
    for arr,key in [('skills','fam'),('combos','combos')]:
        array(f,arr,[[[t.get('id',t.get('a')),t.get('b',0),round(t['weight']*10),t['cost']] for t in l[key]]+[[0]*4]*(16-len(l[key])) for l in rules['levels']])
    array(f,'famSkill',[[textid(t['name']),textid(t['desc']),int(t['enabled']),t['reqSpecial'],t['reqFamPct']] for t in rules['famSkills']])
    array(f,'bottles',[[textid(b['name']),b['alcohol'],b['specialCard']] for b in rules['drinks']])
    array(f,'tricks',[[textid(t['name']),movieid(t['video'] or 't_player_pukeykiss_a'),*map(textid,t['desc']),*t['required'],*t['param'],*t['extra']] for t in rules['tricks']])
    array(f,'spots',[[round(s['p'][0]*100),round(s['p'][1]*100),round(s['p'][2]*100)] for s in scene['spots']])
    souls=rules['souls'];namesSoul=[s['id'] for s in souls];ghost={g['id']:g for g in scene['ghosts']}
    array(f,'soulData',[[textid(s[k]) for k in ('name','main','sub','accept')]+[s['coin'],s['weight'],s['minLevel'],s['needSpecial'],int(bool(s['needTip'])),namesSoul.index(s['needSouls'][0]) if s['needSouls'] else -1,s['maxBonus'],s['handBonus'],s['freeBonus'],s['unlockDrinks'][0]//10-1 if s['unlockDrinks'] else -1,sum(1<<(j-1) for j in s['rankUp']),s['rankTo'],s['nextFree'],s['nextMax'],s['nextReq'],s['drawCount'],s['boosts'][0]['drink']//10-1 if s['boosts'] else -1,int(s['coinMult'])] for s in souls])
    array(f,'ghostFrames',[[img(g['frames'][i*len(g['frames'])//8]['t']) for i in range(8)] for g in [ghost[k] for k in namesSoul]])
    array(f,'voiceLines',[snd(k.lower()) for k in ['']+keys])
    groups=[];quips=[]
    for s in scripts.values():
        ids=[textid(a['s']) for a in s['nodes'] if a['t'] in ('Dialogue','VoiceSyncDialogue') and textid(a['s'])]
        if not s['name'].startswith(('CS_Battle','CS_Trick')):ids=[]
        groups.append([len(quips),len(ids)]);quips+=ids
    array(f,'voiceGroup',groups);array(f,'quip',quips)
    for name,prefix in [('endingNames','END_'),('endingImages','t_ending_'),('endingVoices','end_')]:
        array(f,name,[(textid(prefix+f'{i*10:03}') if name=='endingNames' else img(prefix+f'{i*10:03}') if name=='endingImages' else snd(prefix+f'{i*10:03}_voice')) for i in range(11)])
    array(f,'past',[textid(k) for k in keys if k.startswith('PAST_')])
    array(f,'notes',[[textid('SYS_MEMO_%03d_'%(i*10)+k) for k in ('TITLE','TEXT')] for i in range(16)])
    array(f,'helpPages',[[textid('HELP_%03d_'%(i*10)+k) for k in ('TITLE','TEXT')] for i in range(7)])
    array(f,'trophies',[[textid('TROPHY_%02d_'%(i+1)+k) for k in ('NAME','TEXT')] for i in range(35)])
    f.write(f'constexpr int creditCount={len(credits)};\n')
save=dest/'state.sav'
if not save.exists():save.write_bytes(b''.join(bytes(496)+b'GOLD-PGS-SAVE01'+bytes([i]) for i in range(2)))
print(len(code),'records',len(keys),'strings',len(credits),'credits',len(sounds),'sounds')
