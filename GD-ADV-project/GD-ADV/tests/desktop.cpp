// Optional Windows harness. The actual firmware and the preview use the same game sources.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#undef near
#include "game.h"
#include "media.h"
#include <cwchar>
#include <cstdio>
#include <cstring>

namespace {
using namespace gd;
Game game;
uint16_t pixels[Width*Height];
unsigned held=0, mouseHeld=0, tapped=0;
bool running=true;
int scale=4;
constexpr DWORD style=WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
struct Bitmap { BITMAPINFOHEADER h; DWORD masks[3]; };
Bitmap bitmap={{sizeof(BITMAPINFOHEADER),Width,-Height,1,16,BI_BITFIELDS,sizeof pixels,0,0,0,0},
               {0xf800,0x07e0,0x001f}};
struct Output {
    HWAVEOUT device=nullptr;
    Mixer mix;
    static constexpr int Blocks=5;
    WAVEHDR headers[Blocks]{};
    int16_t pcm[Blocks][Mixer::Block*2]{};
    int next=0;
    void open() {
        WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,SoundRate,SoundRate*4,4,16,0};
        if (waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) {
            device=nullptr; return;
        }
        for (int i=0;i<Blocks;++i) {
            auto& hdr=headers[i];
            hdr.lpData=reinterpret_cast<LPSTR>(pcm[i]);
            hdr.dwBufferLength=sizeof pcm[i];
            waveOutPrepareHeader(device,&hdr,sizeof hdr);
        }
    }
    void feed() {
        if (!device) return;
        for (int i=0;i<Blocks && !(headers[next].dwFlags & WHDR_INQUEUE);++i) {
            mix.render(game.audio(),pcm[next],game.sd);
            waveOutWrite(device,&headers[next],sizeof(WAVEHDR));
            next=(next+1)%Blocks;
        }
    }
    ~Output() {
        if (!device) return;
        waveOutReset(device);
        for (auto& hdr:headers) waveOutUnprepareHeader(device,&hdr,sizeof hdr);
        waveOutClose(device);
    }
};
unsigned button(WPARAM v) {
    switch(v) {
    case VK_SPACE:return Jump;
    case VK_RETURN:return Accept;
    case VK_BACK: case VK_ESCAPE:return Back;
    case 'A':case VK_LEFT:case VK_OEM_COMMA:return Left;
    case 'D':case VK_RIGHT:case VK_OEM_2:return Right;
    case 'W':case VK_UP:return Up;
    case 'S':case VK_DOWN:return Down;
    case 'R':return Retry;
    case 'P':return Train;
    case 'T':return Demo;
    case 'M':return Mute;
    case 'Z':return Mark;
    case 'X':return Undo;
    case 'Q':return Prev;
    case 'E':return Next;
    case 'C':return Paint;
    case 'G':return Style;
    case 'O':return Config;
    case 'F':return Favorite;
    case 'H':case VK_F1:return Guide;
    case VK_OEM_MINUS:case VK_SUBTRACT:return Quieter;
    case VK_OEM_PLUS:case VK_ADD:return Louder;
    default:return 0;
    }
}
LRESULT CALLBACK route(HWND win,UINT msg,WPARAM key,LPARAM data) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc=BeginPaint(win,&paint);
        SetStretchBltMode(dc,COLORONCOLOR);
        StretchDIBits(dc,0,0,Width*scale,Height*scale,0,0,Width,Height,
                      pixels,reinterpret_cast<BITMAPINFO*>(&bitmap),DIB_RGB_COLORS,SRCCOPY);
        EndPaint(win,&paint);
        return 0;
    }
    case WM_KEYDOWN:
        if (!(data&(1L<<30))) { tapped|=button(key); held|=button(key); }
        return 0;
    case WM_KEYUP: held&=~button(key); return 0;
    case WM_LBUTTONDOWN:
        SetCapture(win);
        mouseHeld=game.point(LOWORD(data)/scale,HIWORD(data)/scale);
        tapped|=mouseHeld;
        return 0;
    case WM_MOUSEMOVE:
        if ((key&MK_LBUTTON) && GetCapture()==win && !mouseHeld &&
            game.screen==Settings && (game.settingFocus==7 || game.settingFocus==8)) {
            int x=short(LOWORD(data))/scale;
            int center=optX[game.settingFocus];
            int value=(x-center+33)/6;
            uint8_t& volume=game.settingFocus==7?game.profile.musicVol:game.profile.fxVol;
            uint8_t target=uint8_t(value<0?0:value>10?10:value);
            if (volume!=target) { volume=target; ++game.profile.sequence; }
        }
        return 0;
    case WM_LBUTTONUP:
        ReleaseCapture();
        mouseHeld=0; return 0;
    case WM_CAPTURECHANGED: mouseHeld=0; return 0;
    case WM_KILLFOCUS:
        held=mouseHeld=tapped=0;
        if (game.screen==Playing) {
            game.advance(0,0);
            game.advance(0,Accept);
        }
        return 0;
    case WM_DESTROY: running=false; return 0;
    }
    return DefWindowProcW(win,msg,key,data);
}
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int visible) {
    using namespace gd;
    wchar_t file[MAX_PATH]={};
    GetModuleFileNameW(nullptr,file,MAX_PATH);
    if (wchar_t* slash=wcsrchr(file,L'\\')) { *slash=0; SetCurrentDirectoryW(file); }
    game.sd=GetFileAttributesW(L"SD\\GDADV")!=INVALID_FILE_ATTRIBUTES;
    game.music=game.sd && hasMusic(1);
    if (strstr(args,"--check")) {
        game.advance(4,game.point(69,63));
        game.advance(4,0);
        if (game.screen!=Garage) return 3;
        game.advance(4,game.point(48,65));
        game.advance(4,0);
        game.draw(pixels);
        if (game.profile.chosen[0]!=1) return 4;
        game.advance(4,Back);
        game.advance(4,0);
        game.advance(4,Demo);
        for (int i=0;i<5200 && game.screen==Playing;++i) {
            game.advance(4,0);
            game.draw(pixels);
        }
        return game.screen==Victory && game.music ? 0:2;
    }
    if (game.sd) restore(game.profile);
    uint32_t saved=game.profile.sequence;
    SetProcessDPIAware();
    while (scale>1 && (GetSystemMetrics(SM_CXSCREEN)<scale*Width+32 ||
                       GetSystemMetrics(SM_CYSCREEN)<scale*Height+100)) --scale;
    WNDCLASSW cls{};
    cls.hInstance=instance;
    cls.lpfnWndProc=route;
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    cls.lpszClassName=L"GD_ADV_Preview";
    if (!RegisterClassW(&cls)) return 1;
    RECT rect={0,0,scale*Width,scale*Height};
    AdjustWindowRect(&rect,style,FALSE);
    HWND win=CreateWindowW(cls.lpszClassName,
        L"Geometry Dash   |   WASD: move    Enter: select    G: garage    O: settings    H: help    Esc: back",
        style,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,
        nullptr,nullptr,instance,nullptr);
    if (!win) return 1;
    game.draw(pixels);
    ShowWindow(win,visible);
    Output player;
    player.open();
    LARGE_INTEGER freq,last;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&last);
    int64_t next=last.QuadPart,credit=0;
    timeBeginPeriod(1);
    while (running && !game.quit) {
        MSG msg;
        while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        if (now.QuadPart>=next && running) {
            int64_t dt=now.QuadPart-last.QuadPart;
            last=now;
            next+=freq.QuadPart/60;
            if (next<now.QuadPart) next=now.QuadPart+freq.QuadPart/60;
            if (dt>freq.QuadPart/10) dt=freq.QuadPart/10;
            credit+=dt*Rate;
            game.advance((int)(credit/freq.QuadPart),held|mouseHeld|tapped);
            tapped=0;
            credit%=freq.QuadPart;
            game.draw(pixels);
            InvalidateRect(win,nullptr,FALSE);
            UpdateWindow(win);
            if (game.sd && game.profile.sequence!=saved && game.screen!=Playing && game.age>100) {
                game.saveOK=persist(game.profile);
                saved=game.profile.sequence;
            }
        }
        player.feed();
        Sleep(1);
    }
    if (game.sd && game.profile.sequence!=saved) persist(game.profile);
    timeEndPeriod(1);
    return 0;
}
