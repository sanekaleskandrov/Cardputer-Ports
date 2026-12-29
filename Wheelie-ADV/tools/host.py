from pathlib import Path
import os,subprocess,sys,shutil
root=Path(__file__).resolve().parents[1]
temp=Path(os.environ['TEMP'])/'opencode'
sys.path.insert(0,str(temp/'frl-tools'))
from PIL import Image,ImageDraw
import numpy as np
work=temp/'wheelie-host'
def rgb(path):
    a=np.frombuffer(path.read_bytes(),dtype='<u2').reshape((135,240))
    return Image.fromarray(np.stack([(a>>11)*255//31,((a>>5)&63)*255//63,(a&31)*255//31],axis=2).astype('u1'))
def sheet(dest,names,w,scale=1):
    im=Image.new('RGB',(w*242-2,((len(names)+w-1)//w)*137-2),'#101318')
    for i,name in enumerate(names):
        im.paste(rgb(work/(name+'.rgb')),(i%w*242,i//w*137))
    im.resize((im.width*scale,im.height*scale),Image.Resampling.NEAREST).save(dest)
if __name__=='__main__':
    (work/'WHEELIE').mkdir(exist_ok=True,parents=True)
    (work/'Firmware').mkdir(exist_ok=True)
    shutil.copyfile(root/'Firmware/WC169.PAK',work/'Firmware/WC169.PAK')
    for f in (root/'main').glob('*.*'):shutil.copyfile(f,work/f.name)
    cmd=[temp/'cru-zig/ziglang/zig.exe','c++','-DHOST','-O2','-Wall','-Wextra','-Werror','-std=c++17',
         '-ffp-contract=off','-fno-exceptions','-fno-rtti','-nostdlib++','-Wno-unused-function','wheelie.cpp','-o','test.exe']
    if '--ubsan' in sys.argv:cmd.extend(['-fsanitize=undefined','-fno-sanitize-recover=all'])
    subprocess.run(cmd,cwd=work,check=True)
    subprocess.run([work/'test.exe'],cwd=work,check=True)
    sheet(work/'views.png','tracks tracks2 garage pax paint colors rider wheels suspension start free lift pause fall fail jump win trick winter help settings bridge barrels map05'.split(),4)
    sheet(work/'contacts.png','lift scrape impact fall front jump'.split(),3,2)
    sheet(work/'maps.png',[f'map{n:02d}' for n in range(14)],3)
    sheet(work/'bikes.png',[f'bike{n:02d}' for n in range(1,83)],7)
