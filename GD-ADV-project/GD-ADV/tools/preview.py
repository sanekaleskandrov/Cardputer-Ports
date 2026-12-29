"""Turn native test framebuffers into a contact sheet, no artwork added."""
import argparse
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('frames',nargs='*')
parser.add_argument('--out',default='Preview.png')
args=parser.parse_args()
names = args.frames or ['menu','cube','ship','ball','pink','green']
scale = 2 if len(names)>6 else 3
w,h = 240*scale,135*scale
gap=10
sheet=Image.new('RGB',(2*w+gap*3,(len(names)+1)//2*(h+gap)+gap),(8,13,28))
for i, key in enumerate(names):
    buf=(root/'tests'/f'{key}.rgb').read_bytes()
    data=bytearray()
    for pix in memoryview(buf).cast('H'):
        data.extend(((pix>>11)*255//31, ((pix>>5)&63)*255//63, (pix&31)*255//31))
    img=Image.frombytes('RGB',(240,135),bytes(data))
    sheet.paste(img.resize((w,h),Image.Resampling.NEAREST),
                (gap+(i%2)*(w+gap),gap+(i//2)*(h+gap)))
sheet.save(root/args.out)
