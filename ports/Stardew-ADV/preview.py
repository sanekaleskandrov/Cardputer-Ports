import os,subprocess,imageio_ffmpeg
from pathlib import Path
from PIL import Image
root=Path(__file__).parent
work=Path(os.environ['TEMP'])/'opencode/gold-SDV-host'
def board(name,items):
    out=Image.new('RGB',(960,len(items)//2*270))
    for j,key in enumerate(items):
        im=Image.open(root/f'Preview/SDV-{key}.png')
        out.paste(im.resize((480,270),0),(480*(j%2),270*(j//2)))
    out.save(root/(name+'.png'))
board('gameplay',['title','harvest','town','talk','shop','fish'])
board('seasons',['harvest','summer','fall','winter'])
board('festivals',['egg','luau','fair','star'])
board('mines',['mine','cave','frost','lava'])
board('life',['home','map','pierre','beach','coop','barn','club','bundle'])
board('menus',['create','letter','bag','report','pause','night'])
board('story',['grandpa','robin','ceremony','willy','leo','birdie'])
board('island',['voyage','pier','jungle','bungalow','resort','forge'])
board('adventure',['north','volcano','swamp','desert','qi','choice'])
board('finale',['wedding','evaluation','walnuts','journal','summit','ending'])
raw=work/'preview.raw';audio=work/'preview.pcm'
seconds=raw.stat().st_size/64800/25
assert abs(seconds-audio.stat().st_size/64000)<.066
print('Preview seconds',seconds)
subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(),'-y','-loglevel','error','-f','rawvideo','-pixel_format','rgb565be',
    '-video_size','240x135','-framerate','25','-i',raw,'-f','s16le','-ar','16000','-ac','2','-i',audio,
    '-vf','scale=960:540:flags=neighbor,format=yuv420p','-c:v','libx264','-preset','veryfast','-crf','18',
    '-c:a','aac','-b:a','96k','-movflags','+faststart',root/'preview.mp4'],check=True)
