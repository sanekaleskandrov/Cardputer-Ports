"""Build the RAM-only BinDeck application or its desktop test harness."""
import hashlib, os, re, shutil, struct, subprocess, sys
from pathlib import Path

root=Path(__file__).resolve().parent
tmp=Path(os.environ['TEMP'])/'opencode'
work=tmp/'sa-adv-build'
work.mkdir(exist_ok=True)
board=root/'board'
def read(p):return p.read_text('utf8')
def write(p,s):(work/p).write_text(s,'utf8')
def run(*cmd):subprocess.run(cmd,cwd=work,check=True)
def copy(p):shutil.copyfile(p,work/p.name)
def part(s,a,b):return s[s.index(a):s.index(b,s.index(a))]

copy(board/'game.h')
copy(board/'font.inc')
copy(root/'game.cpp')
if '--host' in sys.argv:
    zig=tmp/'cru-zig/ziglang/zig.exe'
    run(zig,'c++','-O2','-fno-exceptions','-fno-strict-aliasing','-std=c++17','-o','test.exe','game.cpp')
    subprocess.run([work/'test.exe'],cwd=root,check=True)
    from PIL import Image
    for p in work.glob('*.rgb'):
        im=Image.frombytes('RGB',(240,135),p.read_bytes(),'raw','BGR;16')
        im.resize((720,405),Image.Resampling.NEAREST).save(root/(p.stem+'.png'))
    sys.exit()

components=tmp/'cru-pio/packages/framework-espidf/components'
rom=components/'esp_rom/esp32s3/ld'
tools=tmp/'s3gcc/xtensa-esp-elf/bin'
def cc(name):return tools/('xtensa-esp32s3-elf-'+name+'.exe')
for f in ('board.h','sd.h','display.h','fat.h','entry.S','clock.c','audio.c',
          'ram.ld','platform.cpp','keys.inc'):copy(board/f)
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
    '-I'+str(components/'esp_hw_support/port/esp32s3'),'-I'+str(components/'esp_hw_support/port/include'),
    '-I'+str(components/'esp_hw_support/include/esp_private'),'-c','audio.c','clock.c')
run(cc('g++'),'-O2','-std=c++17','-DVC_RAM',*flags,'-fno-exceptions','-fno-rtti','-fno-threadsafe-statics',
    '-fno-strict-aliasing','-fno-math-errno','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-I.','-c','game.cpp','platform.cpp','entry.S')
run(cc('g++'),'-nostdlib','-Wl,--gc-sections,-Map=sa.map','-T','ram.ld','entry.o','platform.o','game.o','audio.o','clock.o',
    '-L'+str(rom),'-T'+str(components/'soc/esp32s3/ld/esp32s3.peripherals.ld'),*['-Tesp32s3.rom'+x+'.ld' for x in ('','.libc','.libgcc','.newlib','.api')],'-lm','-lgcc','-o','sa.elf')
run(cc('size'),'sa.elf')
os.environ['PYTHONPATH']=str(tmp/'ddtools')
run(sys.executable,'-m','esptool','--chip','esp32s3','elf2image','-o','SA-ADV.bin','sa.elf')
data=(work/'SA-ADV.bin').read_bytes()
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
dest=root/'BinDeck/Firmware'
dest.mkdir(parents=True,exist_ok=True)
(dest/'SA-ADV.bin').write_bytes(data)
print('SA-ADV.bin',len(data),hashlib.sha256(data).hexdigest())
