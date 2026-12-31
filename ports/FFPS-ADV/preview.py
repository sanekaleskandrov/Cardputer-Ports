from pathlib import Path
import os,subprocess,imageio_ffmpeg
from PIL import Image
root=Path(__file__).resolve().parent
work=Path(os.environ['TEMP'])/'opencode/gold-PIZ-host'
def board(name,items):
    out=Image.new('RGB',(960,len(items)//2*270))
    for j,key in enumerate(items):
        im=Image.open(root/f'Preview/PIZ-{key}.png')
        out.paste(im.resize((480,270),Image.Resampling.NEAREST),(480*(j%2),270*(j//2)))
    out.save(root/(name+'.png'))
board('gameplay',['title','catalog','plan','office','scan','alley'])
board('arcades',['pizza','feed','drive','maze'])
board('shift',['lure','vent','report','form','scare','ending'])
board('menus',['title','menu','options','unlocks','retro','recipe'])
board('details',['day','rare','parts','sponsor','orders','court'])
board('playtests',['play'+str(i) for i in [0,1,8,18,19,29,32,33,34,35,36,37,45,47,51,53,54]]+['credits'])
raw=work/'preview.raw';audio=work/'preview.pcm'
seconds=raw.stat().st_size/64800/25
assert abs(seconds-audio.stat().st_size/64000)<.066
print('Preview seconds',seconds)
subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(),'-y','-loglevel','error','-f','rawvideo','-pixel_format','rgb565be',
    '-video_size','240x135','-framerate','25','-i',raw,'-f','s16le','-ar','16000','-ac','2','-i',audio,
    '-vf','scale=960:540:flags=neighbor,format=yuv420p','-c:v','libx264','-preset','veryfast','-crf','18',
    '-c:a','aac','-b:a','80k','-movflags','+faststart',root/'preview.mp4'],check=True)
