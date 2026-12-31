"""Sample only the TLD client area. Used offline to bake the five menu backdrops."""
from pathlib import Path
import os,sys,time,ctypes
import win32gui as gui,win32ui,win32process
from PIL import Image

def capture(pid,handle,count):
    dest=Path(os.environ['TEMP'])/'opencode/tld/menu'
    dest.mkdir(exist_ok=True,parents=True)
    user=ctypes.windll.user32
    user.SetProcessDPIAware()
    assert gui.GetWindowText(handle)=='TLD'
    _,_,w,h=gui.GetClientRect(handle)
    dc=gui.GetDC(handle)
    src=win32ui.CreateDCFromHandle(dc)
    dst=src.CreateCompatibleDC()
    b=win32ui.CreateBitmap()
    b.CreateCompatibleBitmap(src,w,h)
    dst.SelectObject(b)
    start=time.monotonic()
    for j in range(count):
        time.sleep(max(0,start+j/6-time.monotonic()))
        assert win32process.GetWindowThreadProcessId(handle)[1]==pid and gui.GetWindowText(handle)=='TLD'
        if not user.PrintWindow(handle,dst.GetSafeHdc(),3):raise OSError('TLD window unavailable')
        im=Image.frombuffer('RGB',(w,h),b.GetBitmapBits(True),'raw','BGRX',0,1)
        if count==1:im.resize((864,486)).save(dest/'page.png')
        else:im.resize((480,270),Image.Resampling.BILINEAR).save(dest/f'{j:04}.png',compress_level=1)
    dst.DeleteDC();src.DeleteDC();gui.ReleaseDC(handle,dc);gui.DeleteObject(b.GetHandle())

if __name__=='__main__':capture(*map(int,sys.argv[1:]))
