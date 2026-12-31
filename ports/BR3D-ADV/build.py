"""Use the local BinDeck toolchain, building entirely outside the card."""
from pathlib import Path
import os
import subprocess
import sys
import shutil
import hashlib
import re
import struct

root = Path(__file__).resolve().parent
tmp = Path(os.environ["TEMP"]) / "opencode"
work = tmp / ("br3d-host" if "--host" in sys.argv else "br3d-build")
work.mkdir(exist_ok=True)
host = "--host" in sys.argv
if host:
    for path in work.glob("*.rgb"):
        path.unlink()

board = root / 'board'
for name in ['game.cpp','rules.h','tests.inc','save.inc','world.inc','clips.h','effects.h','interface.h','front.inc','overlay.inc','counter.h','counter.inc']:
    shutil.copyfile(root/name, work/name)
for name in ['game.h','font.inc','board.h','sd.h','display.h','fat.h','entry.S','clock.c','audio.c','ram.ld','keys.inc']:
    shutil.copyfile(board/name, work/name)

def run(*cmd):
    subprocess.run(cmd, check=True, cwd=work)

if host:
    from PIL import Image
    run(tmp/'cru-zig/ziglang/zig.exe','c++','-O2','-UNDEBUG','-fno-exceptions','-std=c++17','game.cpp','-o','test.exe')
    subprocess.run([work/'test.exe'],check=True,cwd=root)
    for path in work.glob('*.rgb'):
        im=Image.frombytes('RGB',(240,135),path.read_bytes(),'raw','BGR;16')
        im.resize((720,405),Image.Resampling.NEAREST).save(root/(path.stem+'.png'))
    with (work/'preview.raw').open('rb') as f:
        frames=[]
        while buf:=f.read(240*135*2):
            im=Image.frombytes('RGB',(240,135),buf,'raw','BGR;16')
            frames.append(im.resize((480,270),Image.Resampling.NEAREST))
    frames[0].save(root/'preview.gif',save_all=True,append_images=frames[1:],loop=0,duration=80,disposal=2)
    sys.exit()

platform=(board/'platform.cpp').read_text('utf8')
for old,new in [('?"SA"','?"B3"'),('/SA/','/B3/'),('SA RAM','B3 RAM'),('GAMES SA','GAMES B3'),('SA RGB565','B3 RGB565')]:
    platform=platform.replace(old,new)
assert '?"B3"' in platform and '/games/B3/' in platform and 'cmd(24,' not in platform
(work/'platform.cpp').write_text(platform+'\n#include "save.inc"\n','utf8')
components=tmp/'cru-pio/packages/framework-espidf/components'
rom=components/'esp_rom/esp32s3/ld'
binpath=tmp/'s3gcc/xtensa-esp-elf/bin'
def tool(name):
    return binpath/('xtensa-esp32s3-elf-'+name+'.exe')

vectors=(components/'xtensa/xtensa_vectors.S').read_text('utf8')
sections=[]
for i in [4,8,12]:
    for what,end in [('Overflow','rfwo'),('Underflow','rfwu')]:
        begin=vectors.index(f'_Window{what}{i}:')
        body=vectors[begin:vectors.index(end,begin)]
        sections.append(f'.org {64*len(sections)}\n'+re.sub(r'/\*.*?\*/','',body,flags=re.S)+end)
(work/'windows.inc').write_text('\n'.join(sections).replace('.org 0\n',''),'utf8')
(work/'sdkconfig.h').write_text('''#pragma once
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
''','utf8')
include=['-I'+str(components/'esp_rom/esp32s3/include/esp32s3'),'-I'+str(components/'esp_hw_support/port/esp32s3')]
for name in 'soc hal esp_common esp_rom esp_hw_support esp_system esp_hal_mspi log esp_mm xtensa heap esp_pm efuse'.split():
    for sub in 'include esp32s3/include esp32s3/register include/esp32s3 port/esp32s3/include platform_port/include esp32s3 include/port mspi_timing_tuning/include port/include include/esp_private'.split():
        path=components/name/sub
        if path.is_dir():include.append('-I'+str(path))
flags=['-I.','-ffunction-sections','-fdata-sections','-mlongcalls','-mtext-section-literals']
run(tool('gcc'),'-Os','-std=gnu17','-DIDF_TARGET_ESP32S3','-DESP_PLATFORM','-DNDEBUG',*flags,*include,'-c','audio.c','clock.c')
run(tool('g++'),'-O2','-std=c++17','-DVC_RAM',*flags,'-fno-exceptions','-fno-rtti','-fno-threadsafe-statics',
    '-fno-strict-aliasing','-fno-math-errno','-fno-unwind-tables','-fno-asynchronous-unwind-tables',
    '-c','game.cpp','platform.cpp','entry.S')
run(tool('g++'),'-nostdlib','-Wl,--gc-sections,-Map=br.map','-T','ram.ld','entry.o','platform.o','game.o','audio.o','clock.o',
    '-L'+str(rom),'-T'+str(components/'soc/esp32s3/ld/esp32s3.peripherals.ld'),
    *['-Tesp32s3.rom'+x+'.ld' for x in ('','.libc','.libgcc','.newlib','.api')],'-lm','-lgcc','-o','br.elf')
run(tool('size'),'br.elf')
os.environ['PYTHONPATH']=str(tmp/'ddtools')
run(sys.executable,'-m','esptool','--chip','esp32s3','elf2image','-o','BR3D-RAM.bin','br.elf')
data=(work/'BR3D-RAM.bin').read_bytes()
magic,n,_,_,entry=struct.unpack_from('<4BI',data)
assert magic==233 and data[12]==9 and n==2 and data[23]==1 and hashlib.sha256(data[:-32]).digest()==data[-32:]
assert len(data)<=0x5c000 and not entry%4
at=24
ranges=[]
for _ in range(n):
    a,size=struct.unpack_from('<II',data,at)
    at+=8+size
    assert size%4==0 and at<=len(data)
    if a>=0x40374000:assert a<=entry<a+size<=0x403cb700
    else:
        assert 0x3fc88000<=a<a+size<=0x3fcdb700
        a+=0x6f0000
    ranges.append((a,a+size))
assert sorted(ranges)[0][1]<=sorted(ranges)[1][0]
dest=root/'BinDeck/Firmware'
dest.mkdir(parents=True,exist_ok=True)
(dest/'BRM-RAM.bin').write_bytes(data)
save=root/'BinDeck/Games/B3/BR.SAV'
save.parent.mkdir(parents=True,exist_ok=True)
if not save.exists():
    save.write_bytes(b''.join(b'BR-ADV-SAVE1'+bytes([i])+bytes(499) for i in range(2)))
print('BRM-RAM.bin',len(data),hashlib.sha256(data).hexdigest())
