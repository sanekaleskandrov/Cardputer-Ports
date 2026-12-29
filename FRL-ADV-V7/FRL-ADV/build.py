from pathlib import Path
import os,subprocess,sys,hashlib,struct,shutil,json,re
sys.path.insert(0,str(Path(os.environ['TEMP'])/'opencode/frl-tools'))
from PIL import Image
import numpy as np

root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
work=tmp/'frl-build'
loader=root.parent/'BinDeck'/'loader'
pkg=tmp/'cru-pio/packages'
rom=pkg/'framework-espidf/components/esp_rom/esp32s3/ld'
cc=pkg/'toolchain-xtensa-esp-elf/bin/xtensa-esp32s3-elf-gcc.exe'
esp=tmp/'cardputer-esptool-570/esptool-windows-amd64/esptool.exe'
work.mkdir(exist_ok=True)
def run(*args):
    subprocess.run(args,cwd=work,check=True)
if '--reuse' not in sys.argv:
    run(sys.executable,root/'bake.py')
    run(sys.executable,root/'circuits.py')
if not (work/'trees.h').exists() or 'farTree' not in (work/'trees.h').read_text():
    run(sys.executable,root/'trees.py')
# The original prefabs have two opposite hub rotations. The stock wheel
# moves to slot zero on each car, so a single mask by menu index is incorrect.
fleet=json.loads((root/'catalog.json').read_text('utf8'))
inverted={'e36_steering_wheel','kpgc10_frame_steering_wheel_level_2',
          *('steering_wheel_'+k for k in ('326_01','gr01','nrg01','nrg02','nrg03','nrg_fw','nrg_mf','vertex_forever'))}
masks=[]
for car in fleet:
    keys=[key.split('/')[-1] for key in car['slots']['26']]
    assert len(set(keys))==len(keys)==32 and inverted<=set(keys)
    masks.append(sum(1<<j for j,k in enumerate(keys) if k in inverted))
assert len(masks)==24
(work/'steering.h').write_text('static const uint32_t reverseHub[]={'+','.join(hex(k)+'u' for k in masks)+'};\n')
for name in ['game.c','test.h','card.h','menu.h','store.h','vehicle.h','imu.h','bmi_config.h','link.h','peer.h']:shutil.copyfile(root/name,work/name)
shutil.copyfile(loader/'sd.h',work/'sd.h')
fat=(loader/'fat.h').read_text().replace('MAX_FILES=100','MAX_FILES=1').replace('!memcmp(d+8,"BIN",3)','equal(name,"FRL217.PAK")')
(work/'fat.h').write_text(fat)
board=(loader/'board.h').read_text()
board=board[:board.index('    int n=(v&127)-1;')]+'    return v;\n}\n'
(work/'board.h').write_text(board)
display=(loader/'display.h').read_text()
(work/'font.h').write_text(display[display.index('static const char alphabet'):display.index('static void rect')])
(work/'lcd.h').write_text(display[:display.index('enum {BG=')])
(work/'frl.ld').write_text((loader/'stage.ld').read_text().replace('0x40378000','0x40374000').replace('0x3fc90000','0x3fc8fe00').replace('<= 0x8000','<= 0xbe00')+
    '\nASSERT(ADDR(.dram0.bss)+SIZEOF(.dram0.bss)<=0x3fcdb700,"RAM overlaps launcher")\n')
flags=['-std=gnu11','-Wall','-Wextra','-Werror','-Wno-unused-function','-fno-strict-aliasing']
run(tmp/'cru-zig/ziglang/zig.exe','cc','-DHOST','-O2',*flags,'game.c','-o','test.exe')
run(work/'test.exe')
preview=root/'host'
preview.mkdir(exist_ok=True)
sheet=Image.new('RGB',(960,810))
for name in ['start','side','nose','wide','drift','bend','driver','window','rear','brake','home','garage','settings','modes','tracks','miata','tuned','chase','bumper','spoiler','kit','interior','motor','livery','points','focus','edit','orbit','wheels','english','layers','room','design','roof','vinylrace','dent','crash']+['model%02d'%i for i in range(24)]:
    px=np.fromfile(work/(name+'.rgb'),dtype='<u2').reshape(135,240)
    colors=np.stack([(px>>11)*255//31,((px>>5)&63)*255//63,(px&31)*255//31],axis=2)
    im=Image.fromarray(colors.astype('uint8'))
    if name.startswith('model'):
        i=int(name[-2:]);sheet.paste(im,(i%4*240,i//4*135))
    else:im.resize((480,270),Image.Resampling.NEAREST).save(preview/(name+'.png'))
sheet.save(preview/'fleet.png')
for side in range(2):
    sheet=Image.new('RGB',(960,8*135))
    for i in range(32):
        im=Image.frombytes('RGB',(240,135),(work/f'rim{side}_{i:02}.rgb').read_bytes(),'raw','BGR;16')
        sheet.paste(im,(i%4*240,i//4*135))
    sheet.save(preview/('steering-right.png' if side else 'steering-left.png'))
for label,count in [('wheel',24),('start',16),('tracklist',1),('slope',16)]:
    sheet=Image.new('RGB',(960,135*((count+3)//4)))
    for i in range(count):
        filename=label+('%02d'%i if count>1 else '')
        if label=='slope' and (i<4 or not (work/(filename+'.rgb')).exists()):continue
        im=Image.frombytes('RGB',(240,135),(work/(filename+'.rgb')).read_bytes(),'raw','BGR;16')
        sheet.paste(im,(i%4*240,i//4*135))
        if i in (0,4,5,7,12,15):im.resize((480,270),Image.Resampling.NEAREST).save(preview/(filename+'.png'))
    if count>1:sheet.save(preview/(label+'-all.png'))
Image.frombytes('RGB',(240,135),(work/'power.rgb').read_bytes(),'raw','BGR;16').resize((480,270),Image.Resampling.NEAREST).save(preview/'power.png')
db=json.loads((tmp/'vc-copy-ram/build/compile_commands.json').read_text('utf8'))
inc=re.findall(r'-I[^ ]+',next(e['command'] for e in db if e['file'].endswith('copy.c')))
components=pkg/'framework-espidf/components'
shutil.copyfile(root.parent/'reVC-ADV/ram/clock.c',work/'clock.c')
run(cc,'-Os','-std=gnu17','-DIDF_TARGET_ESP32S3','-DESP_PLATFORM','-DNDEBUG','-ffunction-sections',
    '-fdata-sections','-mtext-section-literals','-mlongcalls',*inc,
    '-I'+str(components/'esp_hw_support/port/esp32s3'),'-I'+str(components/'esp_hw_support/port/include'),
    '-I'+str(components/'esp_hw_support/include/esp_private'),'-c','clock.c')
run(cc,*flags,*(['-DTEST_KEYS'] if '--test' in sys.argv else []),'-Os','-ffreestanding','-fno-builtin','-nostdlib','-fdata-sections','-ffunction-sections',
    '-mlongcalls','-mtext-section-literals','-Wl,--gc-sections','-Wl,-Map=game.map','-T','frl.ld',
    '-T',components/'soc/esp32s3/ld/esp32s3.peripherals.ld','-L'+str(rom),
    *['-Tesp32s3.rom'+x+'.ld' for x in ('','.libc','.libgcc','.newlib','.api')],
    'game.c','clock.o','-lgcc','-o','game.elf')
name='FRL-RAM.bin'
run(esp,'--chip','esp32s3','elf2image','--flash-size','8MB','--flash-mode','dio','--flash-freq','80m','-o',name,'game.elf')
raw=(work/name).read_bytes()
assert raw[:2]==b'\xe9\x02' and raw[12:14]==b'\x09\0' and raw[23]==1 and len(raw)<=0x5c000 and not len(raw)%16
assert hashlib.sha256(raw[:-32]).digest()==raw[-32:]
entry=struct.unpack_from('<I',raw,4)[0]
pos=24;checksum=239;code=False
for _ in range(2):
    addr,size=struct.unpack_from('<II',raw,pos);pos+=8
    print(hex(addr),size)
    assert not (addr|size)&3 and size
    if addr==0x40374000:code=addr<=entry<addr+size<=0x4037fe00
    else:assert addr==0x3fc8fe00 and addr+size<=0x3fcdb700
    for b in raw[pos:pos+size]:checksum^=b
    pos+=size
assert code and entry%4==0 and raw[-33]==checksum and 33<=len(raw)-pos<=48
dest=tmp/'frl-test' if '--test' in sys.argv else root/'Firmware'
dest.mkdir(exist_ok=True)
shutil.copyfile(work/name,dest/name)
shutil.copyfile(work/'FRL217.PAK',dest/'FRL217.PAK')
print(name,len(raw),hashlib.sha256(raw).hexdigest())
