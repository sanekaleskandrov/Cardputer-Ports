"""Package only generated P1 files, project sources and local previews."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import hashlib,re

root=Path(__file__).resolve().parent
deck=root/'BinDeck'
items=[deck/'Firmware/POSTAL.bin']+[deck/'Games/P1'/name for name in
    ('CAST.BIN','SCRIPT.BIN','ART.BIN','FX.BIN','MAPS.BIN','SOUND.PCM','GAME.SAV')]
def archive(name,base,paths):
    with ZipFile(root/name,'w',compression=ZIP_DEFLATED,compresslevel=6) as out:
        for path in paths:out.write(path,path.relative_to(base).as_posix())
    with ZipFile(root/name) as z:assert z.testzip() is None
    print(name,(root/name).stat().st_size)

assert items[-1].read_bytes()==b''.join(b'POSTAL-ADV01'+bytes([i])+bytes(499) for i in range(2))
archive('POSTAL-Cardputer-ADV.zip',deck,items)
sources=[root/'README.md',*sorted((root/'board').glob('*'))]
for ext in ('py','h','inc','cpp'):sources.extend(sorted(root.glob('*.'+ext)))
archive('POSTAL-ADV-source.zip',root,sources)
titles=re.findall(r'"([^"]+)"',(root/'levels.h').read_text())
assert len(titles)==23
frames=[('title','Заставка'),('menu','Меню'),('diary','Дневник'),('home','Старт'),('map','Карта'),
        ('fence','Home · у забора'),('gate','Home · выход через калитку'),
        ('combat','Бой'),('throw','Бросок гранаты'),('sentry','Турель'),('clear','Итоги Home')]+[
        (f'level{i}',f'{i:02} · {s}') for i,s in enumerate(titles,1)]+[('ending','Финал'),('credits','Титры')]
page='''<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>POSTAL · Cardputer ADV</title><style>
body{background:#140e0b;color:#fce5c7;max-width:1250px;margin:auto;padding:3vw;font:16px monospace}
main{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,360px),1fr));gap:22px}
h1,b{color:#ffb346}figure{margin:0}img,video{width:100%;image-rendering:pixelated}video{max-width:720px}
figcaption{margin-top:7px}a{color:inherit}</style><h1>POSTAL / CARDPUTER ADV</h1>
<p>240 × 135 · Кадры хостовой сборки. Нажми на картинку, чтобы открыть отдельно.</p>
<video src="preview.mp4" controls poster="combat.png"></video>
<h2>Home · Medium · Полное прохождение автопилотом</h2>
<video src="home-run.mp4" controls preload="metadata" poster="home.png"></video><h2>Кадры игры</h2><main>'''
for key,title in frames:
    page+=f'<figure><a href="{key}.png"><img src="{key}.png" alt="{title}"></a><figcaption>{title}</figcaption></figure>\n'
(root/'gallery.html').write_text(page+'</main></html>',encoding='utf8')
archive('POSTAL-ADV-gallery.zip',root,[root/'gallery.html',root/'preview.mp4',root/'preview.gif',root/'home-run.mp4',
       *[root/(key+'.png') for key,_ in frames]])
(root/'SHA256.txt').write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(deck).as_posix()}\n' for p in items))
