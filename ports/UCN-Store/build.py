"""Build the RAM-only BinDeck application or its desktop test harness."""
import hashlib, os, re, shutil, struct, subprocess, sys
from pathlib import Path

kit=Path(__file__).resolve().parent
root=globals().get('app_root',kit)
tmp=Path(os.environ['TEMP'])/'opencode'
game=globals().get('app_id','UCN')
stem=globals().get('app_stem',game)
work=Path(os.environ.get('DECK_STORE_BUILD',str(tmp/'adv-store')))/(stem.lower()+('-host' if '--host' in sys.argv else '-s3'))
work.mkdir(exist_ok=True,parents=True)
board=kit/'board'
def read(p):return p.read_text('utf8')
def write(p,s):(work/p).write_text(s,'utf8')
def run(*cmd):subprocess.run(cmd,cwd=work,check=True)
def copy(p):shutil.copyfile(p,work/p.name)
def part(s,a,b):return s[s.index(a):s.index(b,s.index(a))]

copy(board/'game.h')
copy(board/'font.inc')
for f in globals().get('shared_includes',()):copy(f)
def lcd_text(s):return re.sub('[А-Я]',lambda m:'\\%03o'%(128+ord(m[0])-ord('А')),s)
main=read(root/'game.cpp')
if game=='TLD' and '--host' not in sys.argv:
    # This mixer repeats each 8 kHz mono sample four times for 16 kHz stereo.
    # Let the DMA queue repeat it twice for the board's mono output instead.
    for old,new in [('int16_t samples[2048];','int16_t samples[512];'),
                    ('for(int j=0;j<4;j++)samples[4*i+j]=v*s.volume;','samples[i]=v*s.volume;')]:
        assert main.count(old)==1
        main=main.replace(old,new)
write('game.cpp',f'#define CS 0\n#define GAME "{game}"\n'+lcd_text(main))
for f in root.glob('*.inc'):
    src=read(f)
    if game=='SDV' and f.name!='locale.inc':
        copy(f)
        continue
    if game not in ('SDV','TLD'):src=re.sub('[а-яёЁ]',lambda m:m[0].upper().replace('Ё','Е'),src)
    if game=='TER' and f.name in ('art.inc','interface.inc','items.inc','play.inc'):
        src=re.sub(r'"([^"\n]*)"',lambda m:m[0] if m[1].endswith('.inc') else m[0].upper(),src)
    write(f.name,lcd_text(src))
if '--host' in sys.argv:
    zig=tmp/'cru-zig/ziglang/zig.exe'
    run(zig,'c++','-O2','-UNDEBUG','-fno-exceptions','-fno-strict-aliasing','-std=c++17','-o','test.exe','game.cpp')
    subprocess.run([work/'test.exe',str(work)],cwd=root,check=True)
    from PIL import Image
    for p in work.glob('*.rgb'):
        import numpy as np
        im=Image.frombytes('RGB',(240,135),np.frombuffer(p.read_bytes(),'>u2').astype('<u2').tobytes(),'raw','BGR;16')
        preview=globals().get('output_root',root)/'Preview'
        preview.mkdir(exist_ok=True)
        im.resize((720,405),Image.Resampling.NEAREST).save(preview/(game+'-'+p.stem+'.png'))
    sys.exit()

sys.path.insert(0,str(root.parent/'ADV-StoreKit'))
import fatbuild
fatbuild.prepare(root,work,tmp,stem,game)
components=tmp/'cru-pio/packages/framework-espidf/components'
rom=components/'esp_rom/esp32s3/ld'
tools=tmp/'s3gcc/xtensa-esp-elf/bin'
def cc(name):return tools/('xtensa-esp32s3-elf-'+name+'.exe')
for f in ('board.h','sd.h','display.h','fat.h','decklang.h','entry.S','clock.c','audio.c',
           'ram.ld','keys.inc'):copy(board/f)
platform=read(board/'platform.cpp').replace('GAME_ID',game)+globals().get('platform_tail','')
write('platform.cpp',('#include "required.h"\n' if stem!=game else '')+platform)
code=read(components/'xtensa/xtensa_vectors.S')
sections=[]
for i in [4,8,12]:
    for what,end in [('Overflow','rfwo'),('Underflow','rfwu')]:
        body=part(code,f'_Window{what}{i}:',end)
        sections.append(f'.org {64*len(sections)}\n'+re.sub(r'/\*.*?\*/','',body,flags=re.S)+end)
write('windows.inc','\n'.join(sections).replace('.org 0\n',''))
write('sdkconfig.h','''#pragma once
#define CONFIG_IDF_TARGET_ESP32S3 1
#define CONFIG_IDF_TARGET_ARCH_XTENSA 1
#define CONFIG_IDF_TARGET "esp32s3"
#define CONFIG_XTAL_FREQ 40
#define CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ 240
#define CONFIG_ESP_REV_MIN_FULL 0
#define CONFIG_LOG_DEFAULT_LEVEL 0
#define CONFIG_LOG_MAXIMUM_LEVEL 0
#define CONFIG_LOG_VERSION 1
#define CONFIG_ESP32S3_REV_MIN_FULL 0
#define CONFIG_SOC_XTAL_FREQ_MHZ 40
''')
inc=['-I.','-I'+str(components/'esp_rom/esp32s3/include/esp32s3')]+['-I'+str(components/name/d) for name in
    'soc hal esp_common esp_rom esp_hw_support esp_system esp_hal_mspi log esp_mm xtensa heap esp_pm efuse'.split()
    for d in ['include','esp32s3/include','esp32s3/register','include/esp32s3','port/esp32s3/include','platform_port/include','esp32s3','include/port','mspi_timing_tuning/include']
    if (components/name/d).is_dir()]
flags=['-ffunction-sections','-fdata-sections','-mlongcalls','-mtext-section-literals']
run(cc('gcc'),'-Os','-std=gnu17','-DIDF_TARGET_ESP32S3','-DESP_PLATFORM','-DNDEBUG',*flags,*inc,
    *(['-DLONGDRIV_STORE'] if game=='TLD' else []),
    '-I'+str(components/'esp_hw_support/port/esp32s3'),'-I'+str(components/'esp_hw_support/port/include'),
    '-I'+str(components/'esp_hw_support/include/esp_private'),'-c','audio.c','clock.c')
run(cc('g++'),'-Os','-std=c++17','-DVC_RAM',*flags,'-fno-exceptions','-fno-rtti','-fno-threadsafe-statics',
    '-fno-strict-aliasing','-fno-math-errno','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-I.','-c','game.cpp','platform.cpp','entry.S')
run(cc('gcc'),'-Os','-std=gnu17',*flags,'-c','ff.c')
run(cc('g++'),'-nostdlib','-Wl,--gc-sections,-Map=gold.map','-T','ram.ld','entry.o','platform.o','game.o','audio.o','clock.o','ff.o',
    '-L'+str(rom),'-T'+str(components/'soc/esp32s3/ld/esp32s3.peripherals.ld'),*['-Tesp32s3.rom'+x+'.ld' for x in ('','.libc','.libgcc','.newlib','.api')],'-lm','-lgcc','-o','gold.elf')
run(cc('size'),'gold.elf')
os.environ['PYTHONPATH']=str(tmp/'ddtools')
run(sys.executable,'-m','esptool','--chip','esp32s3','elf2image','-o',stem+'.bin','gold.elf')
data=(work/(stem+'.bin')).read_bytes()
magic,n,_,_,entry=struct.unpack_from('<4BI',data)
assert magic==233 and data[12]==9 and n==2 and data[23]==1 and hashlib.sha256(data[:-32]).digest()==data[-32:]
assert len(data)<=0x5c000 and not entry%4
at=24
ranges=[]
for i in range(n):
    a,size=struct.unpack_from('<II',data,at)
    at+=8+size
    assert size%4==0 and at<=len(data)
    if a>=0x40374000:assert a<=entry<a+size<=0x403cb700
    else:
        assert 0x3fc88000<=a<a+size<=0x3fcdb700
        a+=0x6f0000
    ranges.append((a,a+size))
assert sorted(ranges)[0][1]<=sorted(ranges)[1][0]
dest=globals().get('output_root',root)/'BinDeck/Firmware'
dest.mkdir(parents=True,exist_ok=True)
(dest/(stem+'.bin')).write_bytes(data)
print(stem,len(data),hashlib.sha256(data).hexdigest())
