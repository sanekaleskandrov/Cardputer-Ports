"""Build a dedicated RAM-only receiver. Never modify the shared VC project."""
from pathlib import Path
import os, shutil, subprocess

root=Path(__file__).resolve().parent
base=root.parent/'reVC-ADV/sd-transfer'
tmp=Path(os.environ['TEMP'])/'opencode'
src=tmp/'frl-copy-src'
src.mkdir(exist_ok=True)
(src/'main').mkdir(exist_ok=True)
for file in ('CMakeLists.txt','main/CMakeLists.txt','sdkconfig.defaults'):
    shutil.copyfile(base/file,src/file)
text=(base/'main/copy.c').read_text('utf8')
def section(start,end,body):
    global text
    a=text.index(start)
    text=text[:a]+body+text[text.index(end,a+len(start)):]
section('static const char* names[]','static unsigned char buf',
        'static const char* names[]={"/sd/Firmware/FRL-RAM.bin","/sd/Firmware/FRL217.PAK"};\n')
section('static int upgrade;','static int rx','static int upgrade;\nstatic const char oldImage[]="/sd/Firmware/FRL-RAM.b01";\n')
text=text.replace('size>64000000','size>(id?16000000:0x5c000)')
text=text.replace('455616','180960').replace('0xd372841b','0xae3b2501').replace('size>448*1024||size<400000','size<90000')
text=text.replace('static const char oldImage[]="/sd/Firmware/FRL-RAM.b01";',
                  'static const char *const backups[]={"/sd/Firmware/FRL-RAM.b06","/sd/Firmware/FRL217.p06"};')
text=text.replace('oldImage','backups[id]').replace('id||st.st_size!=180960||size<90000',
    'st.st_size!=(id?3388732:94576)||size<(id?3000000:80000)')
text=text.replace('expected=180960;checksum=0xae3b2501;', 'expected=id?3388732:94576;checksum=id?0xa4378737:0xeefb9219;')
assert '0xa4378737' in text and 'st.st_size!=(id?' in text
text=text.replace('FRL217.p06','FRL217.p07').replace('3388732','3893614').replace('0xa4378737','0x8b917fff')
section('        snprintf(tmp','        if(stat(tmp','        snprintf(tmp,sizeof tmp,"/sd/Firmware/frl%02u.tmp",i);\n')
section('        if(id==14','        if(i==99','')
section("        if(c=='V'","        if(c=='B'",'')
assert '0xeefb9219' in text and 'reVC' not in text and 'Games/' not in text
(src/'main/copy.c').write_text(text,'utf8')
script=(base/'build.ps1').read_text().replace('vc-copy-ram','frl-copy-ram')
(src/'build.ps1').write_text(script)
subprocess.run(['powershell','-NoProfile','-ExecutionPolicy','Bypass','-File',src/'build.ps1'],check=True)
