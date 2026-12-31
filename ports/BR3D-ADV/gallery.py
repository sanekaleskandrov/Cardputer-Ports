"""Package the host captures and build a self-contained offline viewer."""
from base64 import b64encode
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from html import escape
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont
import sys

root = Path(__file__).resolve().parent
sections = [
    ('Табло и дефибриллятор', ['Первый раунд', 'Включение табло', 'Два заряда', 'Второй раунд',
        'Четыре заряда', 'Последний заряд', 'Лечение', 'После выстрела', 'Финальный раунд',
        'Шесть зарядов', 'Проверка соединения', 'Дефибриллятор', 'До обрыва провода',
        'Помехи', 'После обрыва провода', 'Подпись в Double or Nothing', 'Игра вчетвером']),
    ('Крупные планы', ['Ножовка','Лупа','Пиво','Пачка сигарет','Наручники',
                       'Просроченное лекарство','Одноразовый телефон','Адреналин','Инвертор']),
    ('Меню', ['Заставка', 'Главное меню', 'Настройки', 'Звук и видео', 'Выбор языка',
              'Английский интерфейс', 'Управление', 'Назначение клавиш', 'Игра на одном устройстве', 'Титры']),
    ('Вступление', ['Уборная', 'У зеркала', 'Выбор режима', 'Загрузка терминала', 'Рекорды',
                    'Статистика', 'Выход из уборной', 'Клуб', 'Дверь в игровую комнату',
                    'Вход в комнату']),
    ('Печатная машинка', ['Бланк отказа','Клавиатура','Набор имени','Первая буква',
                        'Подпись','Закрытие крышки','Подписанный бланк','Имя отклонено']),
    ('За столом', ['Расклад патронов', 'Зарядка', 'Стол', 'Дилер', 'Выбор цели',
                  'Выдача предметов', 'Зарядка следующей партии', 'Стол с предметами',
                  'Инвентарь', 'Прицеливание', 'Ход дилера', 'Дилер использует пиво',
                  'Ножовка', 'Пиво', 'Лупа', 'Звонок', 'Инвертор', 'Сигареты', 'Лекарство',
                  'Наручники', 'Адреналин', 'Реанимация']),
    ('Финалы', ['Всё или ничего', 'Чемодан', 'Выигрыш', 'Автомобиль', 'Итоги игры',
                'Птицы', 'Ворота', 'За воротами', 'Полёт', 'Повторная игра']),
]
shots = """round1 counterBoot health round2 four lastCharge healed hit round3 six console defib
beforeCut interference broken doubleHealth localHealth
detail-1 detail-2 detail-3 detail-4 detail-5 detail-6 detail-7 detail-8 detail-9
splash menu options video languages english controller bindings local credits
bath bathroom pills boot crt statistics kick lobby door entry
waiverPickup form typing punch printed closing signedPage rejected
deal loading table dealer target supply insert full items aim enemy aiBeer saw beer glass
phone inverter smoke medicine cuffs syringe rescue
offer case cash car statement birds heaven gateway flight retry""".split()
assert len(shots)==len(set(shots))==sum(len(labels) for _,labels in sections)
def frame(key,scale=1,folder=root):
    with Image.open(folder/(key+'.png')) as im:
        assert im.size==(720,405)
        return im.convert('RGB').resize((240*scale,135*scale),Image.Resampling.NEAREST)

def grid(name,keys,cols,scale=2):
    w,h=240*scale+6,135*scale+6
    result=Image.new('RGB',(cols*w-6,((len(keys)+cols-1)//cols)*h-6),'#30261d')
    for i,key in enumerate(keys):
        result.paste(frame(key,scale),(i%cols*w,i//cols*h))
    result.save(root/(name+'.png'))

grid('gallery',shots,8,1)
grid('proof','typing printed health lobby rescue dealer deal phone detail-9'.split(),3)
grid('closeups',shots[17:26],3)
grid('counter','round1 health round2 four lastCharge healed round3 six console beforeCut interference broken'.split(),3)
grid('typewriter','waiverPickup form typing punch printed closing'.split(),2)
extras=['gallery','proof','closeups','counter','typewriter']
if len(sys.argv)>1:
    old=Path(sys.argv[1])
    comp=Image.new('RGB',(1448,1274),'#211b16')
    draw=ImageDraw.Draw(comp)
    font=ImageFont.truetype('arialbd.ttf',22)
    for x,label,folder in [(0,'БЫЛО',old),(728,'СТАЛО',root)]:
        draw.text((x+360,21),label,font=font,anchor='mm',fill='#ffdb99')
        for i,key in enumerate(('form','lobby','rescue')):
            if key=='form' and folder==root:key='typing'
            comp.paste(frame(key,3,folder),(x,43+i*413))
    comp.save(root/'comparison.png')
    extras.append('comparison')
with ZipFile(root/'BRM-Screenshots.zip','w',ZIP_DEFLATED) as archive:
    for i,key in enumerate(shots,1):
        filename=f'{i:02}-{key}.png'
        buf=BytesIO()
        frame(key).save(buf,'PNG')
        archive.writestr('240x135/'+filename,buf.getvalue())
        archive.write(root/(key+'.png'),'720x405/'+filename)
    for key in extras:archive.write(root/(key+'.png'),key+'.png')

page = ['''<!doctype html><html lang="ru"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Buckshot Roulette · Cardputer ADV</title>
<style>
*{box-sizing:border-box}body{max-width:1320px;margin:auto;padding:3vw;background:#100e0c;color:#f8eed8;font:16px system-ui}
h1{font: bold clamp(28px,5vw,58px) Georgia,serif;margin:12px 0}p{color:#c7baaa;line-height:1.55}
nav{display:flex;gap:12px;flex-wrap:wrap;margin:25px 0}a,button{color:inherit;text-decoration:none;background:#221e18;border:0;padding:10px 15px;cursor:pointer;font:inherit}
a:hover,button:hover,:focus-visible{color:#ffd642;outline:2px solid #ffd642}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,290px),1fr));gap:16px}
h2{color:#ffd642;padding-top:20px}figure{margin:0}figure a{display:block;padding:0}
img{display:block;image-rendering:pixelated;width:100%;height:auto}figcaption{padding:9px 0}
dialog{background:#100e0c;border:0;padding:12px;width:min(96vw,1200px);color:inherit}dialog::backdrop{background:#000d}
dialog img{max-height:73vh;object-fit:contain}footer{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-top:12px}
span{flex:1;min-width:120px}footer button{padding:10px 14px}
</style><main><h1>Buckshot Roulette</h1>
<p>Cardputer ADV · '''+str(len(shots))+''' кадров · 240 × 135<br>Снято игровым рендерером на ПК. Нажмите на кадр, чтобы рассмотреть его крупнее.</p><nav>''']
page.extend(f'<a href="#s{i}">{title}</a>' for i, (title, _) in enumerate(sections))
page.append('</nav>')
with ZipFile(root / 'BRM-Screenshots.zip') as archive:
    files = sorted(n for n in archive.namelist() if n.startswith('240x135/'))
    assert len(files) == sum(len(labels) for _, labels in sections)
    index = 0
    for i, (title, labels) in enumerate(sections):
        page.append(f'<h2 id="s{i}">{title}</h2><section>')
        for label in labels:
            data = b64encode(archive.read(files[index])).decode('ascii')
            index += 1
            caption = f'{index:02} · {escape(label)}'
            page.append(f'<figure><a href="#frame" aria-label="{caption}"><img width="240" height="135" alt="{escape(label)}" src="data:image/png;base64,{data}"></a><figcaption>{caption}</figcaption></figure>')
        page.append('</section>')
page.append('''</main><dialog id="frame" aria-label="Просмотр кадра"><img alt=""><footer>
<button aria-label="Предыдущий кадр">←</button><button aria-label="Следующий кадр">→</button>
<span></span><button>Закрыть</button></footer></dialog>
<script>
const frames=[...document.querySelectorAll('figure')],viewer=document.querySelector('dialog');
let current=0;
function show(n){
 current=(n+frames.length)%frames.length;
 const src=frames[current].querySelector('img'),dst=viewer.querySelector('img');
 dst.src=src.src;dst.alt=src.alt;
 viewer.querySelector('span').textContent=frames[current].querySelector('figcaption').textContent;
 if(!viewer.open)viewer.showModal();
}
frames.forEach((f,i)=>f.querySelector('a').onclick=e=>{e.preventDefault();show(i)});
const [prev,nextFrame,closeFrame]=viewer.querySelectorAll('button');
prev.onclick=()=>show(current-1);nextFrame.onclick=()=>show(current+1);closeFrame.onclick=()=>viewer.close();
viewer.onkeydown=e=>{if(e.key==='ArrowRight')nextFrame.click();if(e.key==='ArrowLeft')prev.click()};
viewer.onclick=e=>{if(e.target===viewer)viewer.close()};
</script></html>''')
(root / 'gallery.html').write_text('\n'.join(page), 'utf8')
