// Windows host only. Blood owns all simulation and audio synthesis.
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <mmdeviceapi.h>
#include <audioclient.h>

// WinMM can return completed headers in batches about 50 ms apart.
// Keep 80 ms queued so delayed notifications do not starve playback.
enum { BLOCKS = 8, SAMPLES = 960, FRAMES = SAMPLES/2, WIDTH = 1060, HEIGHT = 644, MAX_ENGINES = 13 };
static HWAVEOUT device;
static HANDLE completed, ready, ui;
static WAVEHDR queue[BLOCKS];
static int16_t buffers[BLOCKS][SAMPLES];
static unsigned cursor;

// The producer owns COM and the render client. Device notifications pace
// complete 10 ms blocks. UI snapshots measure queued frames, not DAC latency.
// COM IDs from mmdeviceapi.h and audioclient.h for C SDKs without GUID definitions.
static const GUID kCLSID_MMDeviceEnumerator={0xbcde0395, 0xe52f, 0x467c,{ 0x8e,0x3d, 0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const GUID kIID_IMMDeviceEnumerator={0xa95664d2, 0x9614, 0x4f35,{ 0xa7,0x46, 0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const GUID kIID_IAudioClient={0x1cb9ad4c, 0xdbfa, 0x4c32,{ 0xb1,0x78, 0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID kIID_IAudioRenderClient={0xf294acfc, 0x3146, 0x4483,{ 0xa7,0xbf, 0xad,0xdc,0xa7,0xc2,0x60,0xe2}};
static IAudioClient *client;
static IAudioRenderClient *render;
static bool initialized, started;
static UINT32 target_frames;
static volatile LONG queue_ms, underruns;
static bool empty_last;

static void close_shared(void) {
    if (started) IAudioClient_Stop(client);
    if (render) IAudioRenderClient_Release(render);
    if (client) IAudioClient_Release(client);
    if (initialized) CoUninitialize();
    initialized=started=false;
    client=NULL;
    render=NULL;
}

static bool open_shared(void) {
    IMMDeviceEnumerator *enumerator=NULL;
    IMMDevice *endpoint=NULL;
    HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    initialized=SUCCEEDED(hr);
    if (!initialized && hr!=RPC_E_CHANGED_MODE) return false;
    hr=CoCreateInstance(&kCLSID_MMDeviceEnumerator,NULL,CLSCTX_ALL,
        &kIID_IMMDeviceEnumerator,(void **)&enumerator);
    if (SUCCEEDED(hr)) {
        hr=IMMDeviceEnumerator_GetDefaultAudioEndpoint(enumerator,eRender,eMultimedia,&endpoint);
        IMMDeviceEnumerator_Release(enumerator);
    }
    if (SUCCEEDED(hr)) {
        hr=IMMDevice_Activate(endpoint,&kIID_IAudioClient,CLSCTX_ALL,NULL,(void **)&client);
        IMMDevice_Release(endpoint);
    }
    char opt[16];
    DWORD size=GetEnvironmentVariableA("RUGIR_BUFFER_MS",opt,sizeof(opt));
    int ms=size && size<sizeof(opt) ? atoi(opt) : 30;
    if (ms<20 || ms>120) ms=30;
    target_frames=(UINT32)((ms+9)/10)*FRAMES;
    WAVEFORMATEX fmt={WAVE_FORMAT_IEEE_FLOAT,2,48000,384000,8,32,0};
    DWORD flags=AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM|
        AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
    if (SUCCEEDED(hr)) hr=IAudioClient_Initialize(client,AUDCLNT_SHAREMODE_SHARED,
        flags,(REFERENCE_TIME)target_frames*10000000/48000,0,&fmt,NULL);
    UINT32 frames=0;
    if (SUCCEEDED(hr)) hr=IAudioClient_GetBufferSize(client,&frames);
    if (SUCCEEDED(hr) && frames<2*FRAMES) hr=E_FAIL;
    if (target_frames>frames) target_frames=frames;
    if (SUCCEEDED(hr)) hr=IAudioClient_SetEventHandle(client,completed);
    if (SUCCEEDED(hr)) hr=IAudioClient_GetService(client,&kIID_IAudioRenderClient,(void **)&render);
    if (FAILED(hr)) close_shared();
    return SUCCEEDED(hr);
}

static void queue_depth(UINT32 frames) {
    if (started && !frames && !empty_last) InterlockedIncrement(&underruns);
    empty_last=frames==0;
    InterlockedExchange(&queue_ms,(LONG)((frames+FRAMES)/48));
}

static bool write_shared(const float *pcm) {
    UINT32 queued;
    for (;;) {
        if (FAILED(IAudioClient_GetCurrentPadding(client,&queued))) return false;
        if (queued+FRAMES<=target_frames) break;
        if (WaitForSingleObject(completed,1000)!=WAIT_OBJECT_0) return false;
    }
    BYTE *dest=NULL;
    if (FAILED(IAudioRenderClient_GetBuffer(render,FRAMES,&dest))) return false;
    memcpy(dest,pcm,sizeof(float)*SAMPLES);
    if (FAILED(IAudioRenderClient_ReleaseBuffer(render,FRAMES,0))) return false;
    queue_depth(queued);
    if (!started && queued+2*FRAMES>target_frames) {
        if (FAILED(IAudioClient_Start(client))) return false;
        started=true;
        empty_last=false;
    }
    return true;
}

static bool write_legacy(const float *pcm) {
    WAVEHDR *block=&queue[cursor];
    while (block->dwFlags & WHDR_INQUEUE) {
        if (WaitForSingleObject(completed,1000)!=WAIT_OBJECT_0) return false;
    }
    UINT32 queued=0;
    for (int i=0; i<BLOCKS; ++i)
        if (queue[i].dwFlags & WHDR_INQUEUE) queued+=FRAMES;
    queue_depth(queued);
    started=true;
    for (int i=0; i<SAMPLES; ++i) buffers[cursor][i]=(int16_t)(pcm[i]*32767.0f);
    cursor=(cursor+1)%BLOCKS;
    return waveOutWrite(device,block,sizeof(WAVEHDR))==MMSYSERR_NOERROR;
}

// The UI thread can block in a window drag without stopping playback.
// Only scalar snapshots cross threads after initialization.
static HWND panel;
static volatile LONG keys, rpm, throttle, limiting, volume = 100;
static volatile LONG pending, gear, kmh, load, drive_state;
static struct { wchar_t name[129]; int redline, slot; } engines[MAX_ENGINES];
static int engine_count;
static volatile LONG requested, current, position, automatic, room;
static LONG read_state(volatile LONG *p);
// Bench controls are edited on the UI thread. Publish a frozen copy
// before the audio thread starts the run. All lengths use centimetres.
#define PASS_DEFAULTS {120,6000,500,150,20,18,0,1,1,1}
static volatile LONG fly_settings[]=PASS_DEFAULTS;
static volatile LONG fly_run[10], fly_remaining;
int32_t rugir_live_fly(int32_t index) {
    if (index>=0 && index<10) return read_state(&fly_run[index]);
    if (index==-1) {
        if (read_state(&current)!=read_state(&requested))
            InterlockedExchange(&fly_remaining,0);
        return read_state(&fly_remaining);
    }
    if (index<=-2) {
        LONG n= -index-1;
        InterlockedCompareExchange(&fly_remaining,n-1,n);
    }
    return 0;
}

static volatile LONG quick_override[MAX_ENGINES];
enum { SOUND_COUNT = 5, SPACE_COUNT = 4 };
static const struct {
    RECT bounds;
    volatile LONG *mode;
    LONG value;
    const wchar_t *caption;
} choices[] = {
    {{164,396,253,432},&position,0,L"EXTERIOR"},
    {{259,396,348,432},&position,1,L"COCKPIT"},
    {{354,396,441,432},&position,2,L"ENGINE"},
    {{447,396,536,432},&position,3,L"EXHAUST"},
    {{542,396,632,432},&position,4,L"ENG+EXH"},
    {{195,492,300,528},&room,0,L"ROAD"},
    {{306,492,411,528},&room,1,L"TUNNEL"},
    {{417,492,522,528},&room,2,L"GARAGE"},
    {{528,492,632,528},&room,3,L"TRACKSIDE"},
    {{195,444,410,480},&automatic,0,L"MANUAL"},
    {{417,444,632,480},&automatic,1,L"AUTOMATIC"}
};
enum { CHOICES = sizeof(choices)/sizeof(choices[0]) };

static int choice_at(POINT point) {
    for (int i=0; i<CHOICES; ++i)
        if (PtInRect(&choices[i].bounds,point)) return i;
    return -1;
}
// Slots stay fixed when a preset file is missing. The packed live input
// has one decimal digit for the zero-based index, including the custom file.
static const struct { const wchar_t *caption; int extra; } tabs[MAX_ENGINES+2] = {
    {L"",0}, {L"I4",0}, {L"V6",0}, {L"V8",0}, {L"LFA",0},
    {L"F50",0}, {L"M3",0}, {L"",0}, {L"MT-10",16},
    {L"Gallardo",34}, {L"File",0}, {L"S1000R",28}, {L"S1000RR",32}, {L"S1",0}, {L"F2004",20}
};

static RECT tab_rect(int index) {
    int remaining=610, offset=0;
    for (int i=0; i<engine_count; ++i) {
        int extra=tabs[engines[i].slot].extra;
        remaining-=extra;
        if (i<index) offset+=extra;
    }
    RECT r={28+offset+remaining*index/engine_count,70,
            22+offset+remaining*(index+1)/engine_count+tabs[engines[index].slot].extra,106};
    return r;
}

static int tab_at(POINT point) {
    for (int i=0; i<engine_count; ++i) {
        RECT r=tab_rect(i);
        if (PtInRect(&r,point)) return i;
    }
    return -1;
}
static HFONT label_font, digits, compact_digits, tab_font, title;
static const COLORREF white = RGB(244,245,234), muted = RGB(160,171,180),
    orange = RGB(255,104,49), red = RGB(255,69,65), track = RGB(49,56,63);

static LONG read_state(volatile LONG *p) {
    return InterlockedCompareExchange(p, 0, 0);
}

static void fill(HDC dc, int x, int y, int w, int h, COLORREF color) {
    RECT rect = {x,y,x+w,y+h};
    SetDCBrushColor(dc, color);
    FillRect(dc, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
}

// Normalized track position comes from the same geometry as the audio.
static volatile LONG car_x,car_y,current_lap;
enum { OVAL_X=305, OVAL_Y=120, OVAL_W=182, OVAL_H=54 };

void rugir_live_oval(double x,double y,uint64_t lap) {
    InterlockedExchange(&car_x,(LONG)(x*OVAL_W+0.5));
    InterlockedExchange(&car_y,(LONG)(y*OVAL_H+0.5));
    InterlockedExchange(&current_lap,(LONG)lap);
}

static void draw_oval(HDC dc) {
    LONG lap=read_state(&current_lap);
    if (read_state(&room)!=3 || !lap) return;
    int x=OVAL_X+read_state(&car_x), y=OVAL_Y+read_state(&car_y);
    int right=OVAL_X+OVAL_W, bottom=OVAL_Y+OVAL_H;
    HGDIOBJ pen=SelectObject(dc,GetStockObject(NULL_PEN));
    HGDIOBJ brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,RGB(86,98,108));
    RoundRect(dc,OVAL_X-3,OVAL_Y-3,right+3,bottom+3,OVAL_H+6,OVAL_H+6);
    SetDCBrushColor(dc,RGB(17,21,25));
    RoundRect(dc,OVAL_X+3,OVAL_Y+3,right-3,bottom-3,OVAL_H-6,OVAL_H-6);
    fill(dc,OVAL_X+OVAL_W/2-2,bottom-6,4,13,RGB(80,209,183));
    SetDCBrushColor(dc,orange);
    Ellipse(dc,x-6,y-6,x+6,y+6);
    SelectObject(dc,brush);
    SelectObject(dc,pen);
    wchar_t caption[48];
    swprintf(caption,48,L"LAP %ld  /  1.5 KM",lap);
    RECT bounds={OVAL_X,OVAL_Y,right,bottom};
    SetTextColor(dc,white);
    DrawTextW(dc,caption,-1,&bounds,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}

static void label(HDC dc, int x, int y, HFONT font, COLORREF color, const wchar_t *s) {
    SelectObject(dc, font);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, s, lstrlenW(s));
}

enum { FADERS=7, BANDS=24, BAR_X=813, BAR_W=162, FIRST_Y=89, ROW_H=40 };
static volatile LONG faders[FADERS], readings[BANDS+2];
static int dragging=-1;
#include "record.h"
// Logical dashboard coordinates. Scale drawing and hit testing with
// the same centred transform, including on maximized displays.
enum { WIDE_W=1500, WIDE_H=740 };
static volatile LONG wide;
static int view_x,view_y,view_w=WIDTH,view_h=HEIGHT;
static void layout(int w,int h) {
    if (!w || !h) return;
    bool expanded=w>=1270 && w*10>=h*16;
    InterlockedExchange(&wide,expanded);
    int width=expanded?WIDE_W:WIDTH, height=expanded?WIDE_H:HEIGHT;
    double scale=fmin((double)w/width,(double)h/height);
    view_w=(int)lround(scale*width);
    view_h=(int)lround(scale*height);
    view_x=(w-view_w)/2;
    view_y=(h-view_h)/2;
}
static POINT logical(POINT p) {
    p.x=MulDiv(p.x-view_x,wide?WIDE_W:WIDTH,view_w);
    p.y=MulDiv(p.y-view_y,wide?WIDE_H:HEIGHT,view_h);
    return p;
}
#include "dyno.h"

int32_t rugir_live_fader(uint64_t index) {
    return index<FADERS ? read_state(&faders[index]) : 100;
}

void rugir_live_meter(const double *levels,size_t count) {
    if (count!=BANDS+2) return;
    for (size_t i=0; i<count; ++i) {
        double db=levels[i]>0.00001 ? 20.0*log10(levels[i]) : -100.0;
        InterlockedExchange(&readings[i],(LONG)lround(10*db));
    }
}

static void reset_faders(void) {
    for (int i=0; i<FADERS; ++i) InterlockedExchange(&faders[i],100);
}

static int fader_at(POINT p) {
    if (!wide && read_state(&dyno_view)) return -1;
    for (int i=0; i<FADERS; ++i) {
        int y=FIRST_Y+ROW_H*i;
        if (p.x>=BAR_X-6 && p.x<=BAR_X+BAR_W+6 && p.y>=y-14 && p.y<=y+14) return i;
    }
    return -1;
}

static void adjust_fader(int index,int x) {
    int value=(100*(x-BAR_X)+BAR_W/2)/BAR_W;
    InterlockedExchange(&faders[index],value<0 ? 0 : value>100 ? 100 : value);
}

static void draw_mixer(HDC dc) {
    static const wchar_t *const names[FADERS]={L"Exhaust",L"Intake",L"Mechanical",
        L"Gearbox",L"Differential",L"Road",L"Environment"};
    COLORREF teal=RGB(80,209,183);
    wchar_t text[80];
    fill(dc,660,20,1,HEIGHT-42,track);
    label(dc,687,20,title,white,L"MIXER");
    if (!wide) label(dc,806,24,tab_font,teal,L"D   Dyno");
    label(dc,927,24,tab_font,muted,L"Home   Reset");
    fill(dc,687,58,346,1,track);
    for (int i=0; i<FADERS; ++i) {
        int y=FIRST_Y+ROW_H*i;
        int value=read_state(&faders[i]);
        int w=BAR_W*value/100;
        label(dc,687,y-10,label_font,value ? white : muted,names[i]);
        fill(dc,BAR_X,y-3,BAR_W,6,track);
        fill(dc,BAR_X,y-3,w,6,teal);
        fill(dc,BAR_X+w-3,y-9,6,18,dragging==i ? orange : white);
        swprintf(text,80,L"%3d%%",value);
        label(dc,989,y-10,label_font,muted,text);
    }
    fill(dc,687,359,346,1,track);
    label(dc,687,376,label_font,white,L"MASTER   /   PRE-VOLUME");
    label(dc,970,376,label_font,muted,L"dBFS");
    for (int i=0; i<BANDS; ++i) {
        int h=(read_state(&readings[i])+720)/10;
        if (h<0) h=0;
        if (h>72) h=72;
        fill(dc,687+14*i,410,10,72,track);
        fill(dc,687+14*i,482-h,10,h,h>=68 ? orange : teal);
    }
    label(dc,687,485,label_font,muted,L"50 Hz");
    label(dc,856,485,label_font,muted,L"1k");
    label(dc,992,485,label_font,muted,L"10k");
    swprintf(text,80,L"Peak   %.1f        RMS   %.1f",read_state(&readings[BANDS])/10.0,
        read_state(&readings[BANDS+1])/10.0);
    label(dc,687,515,label_font,white,text);
    swprintf(text,80,L"Queue   %ld ms       Underruns   %ld",read_state(&queue_ms),read_state(&underruns));
    label(dc,687,548,label_font,muted,text);
}

static void draw(HDC dest) {
    HDC dc = CreateCompatibleDC(dest);
    RECT client_rect;
    GetClientRect(panel,&client_rect);
    int w=client_rect.right,h=client_rect.bottom;
    if (w<=0 || h<=0) {DeleteDC(dc);return;}
    HBITMAP bitmap = CreateCompatibleBitmap(dest,w,h);
    HGDIOBJ old = SelectObject(dc, bitmap);
    SetBkMode(dc, TRANSPARENT);
    fill(dc,0,0,w,h,RGB(17,21,25));
    int original=SaveDC(dc);
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,wide?WIDE_W:WIDTH,wide?WIDE_H:HEIGHT,NULL);
    SetViewportExtEx(dc,view_w,view_h,NULL);
    SetViewportOrgEx(dc,view_x,view_y,NULL);
    label(dc,28,20,title,orange,L"RUGIR");
    label(dc,122,24,label_font,muted,client ? L"LIVE  /  WASAPI" : L"LIVE  /  WINMM");
    RECT name = {285,24,632,50};
    SelectObject(dc,label_font);
    SetTextColor(dc,white);
    int active=read_state(&current);
    int redline=engines[active].redline;
    DrawTextW(dc,engines[active].name,-1,&name,DT_RIGHT|DT_END_ELLIPSIS|DT_SINGLELINE|DT_NOPREFIX);
    fill(dc,28,58,604,1,track);

    wchar_t text[64];
    if (engine_count>=8) SelectObject(dc,tab_font);
    for (int i=0; i<engine_count; ++i) {
        RECT r=tab_rect(i);
        int slot=engines[i].slot;
        fill(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,i==active ? orange : track);
        SetTextColor(dc,i==active ? RGB(17,21,25) : white);
        DrawTextW(dc,tabs[slot].caption,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    draw_oval(dc);
    SetWindowOrgEx(dc,0,-52,NULL);
    int speed = read_state(&rpm), pedal = read_state(&throttle);
    swprintf(text,64,L"%d",speed);
    if (redline>=10000 || speed>=10000) label(dc,24,81,compact_digits,white,text);
    else label(dc,24,65,digits,white,text);
    label(dc,288,128,title,muted,L"RPM");
    swprintf(text,64,L"LIMIT   %d",redline);
    label(dc,510,128,label_font,muted,text);
    double stats[TELEMETRY];
    AcquireSRWLockShared(&dyno_lock);
    memcpy(stats,telemetry,sizeof stats);
    ReleaseSRWLockShared(&dyno_lock);
    if (stats[9]) label(dc,510,93,label_font,orange,stats[9]==1?L"STOPPING":stats[9]==2?L"OFF   /   I":L"STARTING");
    else if (stats[12]) label(dc,510,93,title,orange,L"LAUNCH");
    else if (read_state(&limiting)) label(dc,510,93,title,red,L"LIMITER");
    for (int i=0; i<55; ++i) {
        COLORREF color = i>=50 ? red : orange;
        fill(dc,28+i*11,170,9,36,(i*redline < speed*55) ? color : track);
    }
    int selected=read_state(&gear), power=read_state(&load), state=read_state(&drive_state);
    label(dc,28,221,label_font,muted,L"GEAR");
    if (selected) swprintf(text,64,L"%d",selected);
    else swprintf(text,64,L"N");
    label(dc,85,215,title,orange,text);
    swprintf(text,64,L"%3d km/h",(int)read_state(&kmh));
    label(dc,156,215,title,white,text);
    if (state==3) label(dc,316,221,label_font,red,L"SHIFT BLOCKED");
    else if (state==5) label(dc,316,221,label_font,orange,L"E TO DRIVE");
    else if (state==4) label(dc,316,221,label_font,orange,L"CLUTCH IN");
    else if (state==6) label(dc,316,221,label_font,orange,L"QS UP");
    else if (state==7) label(dc,316,221,label_font,orange,L"QS DOWN");
    else if (state==2) label(dc,316,221,label_font,red,L"BRAKING");
    else if (state==1) label(dc,316,221,label_font,orange,L"SHIFTING");
    else label(dc,316,221,label_font,muted,selected ? L"IN GEAR" : L"NEUTRAL");
    swprintf(text,64,L"VOLUME   %d%%",(int)read_state(&volume));
    label(dc,510,221,label_font,muted,text);
    fill(dc,28,259,604,1,track);
    swprintf(text,64,L"THROTTLE   %3d%%",pedal);
    label(dc,28,275,label_font,white,text);
    fill(dc,195,281,437,7,track);
    fill(dc,195,281,437*pedal/100,7,orange);
    swprintf(text,64,L"LOAD           %3d%%",power);
    label(dc,28,307,label_font,white,text);
    fill(dc,195,313,437,7,track);
    fill(dc,195,313,437*power/100,7,RGB(80,209,183));
    SetWindowOrgEx(dc,0,0,NULL);
    label(dc,28,404,label_font,white,L"C / V   SOUND");
    label(dc,28,452,label_font,white,L"A   SHIFT MODE");
    label(dc,28,500,label_font,white,L"B   SPACE");
    for (int i=0; i<CHOICES; ++i) {
        RECT r=choices[i].bounds;
        bool on=read_state(choices[i].mode)==choices[i].value;
        bool rider=choices[i].mode==&position && choices[i].value==1 && (engines[active].slot==8 || engines[active].slot==11 || engines[active].slot==12);
        fill(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,on ? RGB(80,209,183) : track);
        SetTextColor(dc,on ? RGB(17,21,25) : white);
        DrawTextW(dc,rider ? L"RIDER" : choices[i].caption,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    fill(dc,28,545,604,1,track);
    label(dc,28,564,label_font,white,L"W   Accelerate       S   Light throttle       Space   Brake       Q / E   Down / Up");
    bool quick=(engines[active].slot==8) != (read_state(&quick_override[active])!=0);
    label(dc,28,598,label_font,muted,L"Shift   Clutch     N   Neutral");
    label(dc,270,598,label_font,quick ? orange : muted,quick ? L"K   QS ON" : L"K   QS OFF");
    label(dc,400,598,label_font,muted,L"- / +   Volume          Esc   Exit");
    if (wide || !read_state(&dyno_view)) draw_mixer(dc);
    else draw_dyno(dc,stats,active,redline);
    draw_recorder(dc);
    if (wide) {
        draw_controls(dc,stats);
        int prev=SaveDC(dc);
        SetWindowOrgEx(dc,660,0,NULL);
        SetViewportOrgEx(dc,view_x+MulDiv(view_w,1060,WIDE_W),view_y,NULL);
        SetViewportExtEx(dc,view_w*11/10,view_h*11/10,NULL);
        draw_dyno(dc,stats,active,redline);
        RestoreDC(dc,prev);
    }
    RestoreDC(dc,original);
    BitBlt(dest,0,0,w,h,dc,0,0,SRCCOPY);
    SelectObject(dc,old);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

static LONG key_mask(WPARAM key) {
    switch (key) {
    case 'S': return 1;
    case 'W': return 2;
    case VK_UP: return 4;
    case VK_SPACE: return 8;
    case VK_DOWN: return 16;
    case VK_SHIFT: return 32;
    case 'Z': return 64;
    default: return 0;
    }
}

static int control_key(POINT p) {
    static const char codes[]="IJZPFXOTU";
    if (!wide || p.y<665 || p.y>=717 || p.x<28 || p.x>=1486 || (p.x-28)%162>=145) return 0;
    return codes[(p.x-28)/162];
}
static bool launch_drag;

static LRESULT CALLBACK events(HWND w, UINT msg, WPARAM key, LPARAM data) {
    switch (msg) {
    case WM_SIZE: layout(LOWORD(data),HIWORD(data)); return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)data)->ptMinTrackSize=(POINT){860,560};
        return 0;
    case WM_LBUTTONDOWN: {
        POINT point={(short)LOWORD(data),(short)HIWORD(data)};
        point=logical(point);
        int command=control_key(point);
        if (command) {
            if (command=='Z') {launch_drag=true;SetCapture(w);}
            SendMessageW(w,WM_KEYDOWN,command,0);
            return 0;
        }
        if (PtInRect(&record_button,point)) {
            InterlockedExchange(&record_request,1);
            return 0;
        }
        dragging=fader_at(point);
        if (dragging>=0) {
            SetCapture(w);
            adjust_fader(dragging,point.x);
            return 0;
        }
        int index=tab_at(point);
        if (index>=0) InterlockedExchange(&requested,index);
        int choice=choice_at(point);
        if (choice>=0) InterlockedExchange(choices[choice].mode,choices[choice].value);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (dragging>=0) adjust_fader(dragging,logical((POINT){(short)LOWORD(data),0}).x);
        return 0;
    case WM_LBUTTONUP:
        if (dragging>=0 || launch_drag) ReleaseCapture();
        dragging=-1;
        return 0;
    case WM_CAPTURECHANGED:
        if (launch_drag) {InterlockedAnd(&keys,~64L);launch_drag=false;}
        dragging=-1;
        return 0;
    case WM_SETCURSOR: {
        POINT point;
        if (LOWORD(data)==HTCLIENT && GetCursorPos(&point) && ScreenToClient(w,&point)) {
            point=logical(point);
            if (control_key(point) || tab_at(point)>=0 || choice_at(point)>=0 || fader_at(point)>=0 || PtInRect(&record_button,point)) {
                SetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32649)));
                return TRUE;
            }
        }
        break;
    }
    case WM_KEYDOWN:
        if (key==VK_ESCAPE) DestroyWindow(w);
        else if (key==VK_HOME) {reset_faders();plot_engine=-1;}
        else if (key=='D' && !(data & (1L<<30))) {
            if (wide) plot_engine=-1;
            else InterlockedXor(&dyno_view,1);
        }
        else if (key=='U' && !(data & (1L<<30))) InterlockedXor(&orbit,1);
        else if (key=='X' && !(data & (1L<<30))) InterlockedXor(&window_open,1);
        else if (key=='O' && !(data & (1L<<30))) InterlockedXor(&bonnet,1);
        else if (key=='T' && !(data & (1L<<30))) InterlockedXor(&street,1);
        else if (dash_action(key) && (dash_action(key)>=6 || !(data & (1L<<30))))
            InterlockedExchange(&action,dash_action(key));
        else if (key_mask(key)) InterlockedOr(&keys,key_mask(key));
        // Latch a tap until the audio thread polls. Ignore key auto-repeat.
        else if (key=='R' && !(data & (1L<<30))) InterlockedExchange(&record_request,1);
        else if (key=='A' && !(data & (1L<<30))) InterlockedXor(&automatic,1);
        else if (key=='K' && !(data & (1L<<30))) InterlockedXor(&quick_override[read_state(&requested)],1);
        else if (key=='C' && !(data & (1L<<30))) InterlockedExchange(&position,read_state(&position)==1 ? 0 : 1);
        else if (key=='V' && !(data & (1L<<30))) InterlockedExchange(&position,(read_state(&position)+1)%SOUND_COUNT);
        else if (key=='B' && !(data & (1L<<30))) {InterlockedExchange(&fly_remaining,0); InterlockedExchange(&room,(read_state(&room)+1)%SPACE_COUNT);}
        else if ((key=='E' || key=='Q' || key=='N') && !(data & (1L<<30)))
            InterlockedExchange(&pending,key=='E' ? 1 : key=='Q' ? 2 : 3);
        else if ((key==VK_OEM_PLUS || key==VK_ADD) && read_state(&volume)<100)
            InterlockedExchangeAdd(&volume,5);
        else if ((key==VK_OEM_MINUS || key==VK_SUBTRACT) && read_state(&volume)>0)
            InterlockedExchangeAdd(&volume,-5);
        return 0;
    case WM_KEYUP:
        if (key_mask(key)) InterlockedAnd(&keys,~key_mask(key));
        return 0;
    case WM_KILLFOCUS: InterlockedExchange(&keys,0); InterlockedExchange(&pending,0); return 0;
    case WM_TIMER: InvalidateRect(w,NULL,FALSE); return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(w,&paint);
        draw(dc);
        EndPaint(w,&paint);
        return 0;
    }
    case WM_DESTROY:
        InterlockedExchange(&keys,-1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w,msg,key,data);
}

static HFONT font(int size, int weight, const wchar_t *face) {
    return CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,face);
}

static DWORD WINAPI dashboard(void *unused) {
    (void)unused;
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = events;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorW(NULL,MAKEINTRESOURCEW(32512));
    wc.lpszClassName = L"RugirLive";
    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int avail_w=work.right-work.left,avail_h=work.bottom-work.top;
    double scale=fmin(1.20,fmin((avail_w-36.0)/WIDE_W,(avail_h-80.0)/WIDE_H));
    bool big=scale*WIDE_W>=1270;
    if (!big) scale=fmin(1.0,fmin((avail_w-36.0)/WIDTH,(avail_h-70.0)/HEIGHT));
    RECT rect = {0,0,(LONG)((big?WIDE_W:WIDTH)*scale),(LONG)((big?WIDE_H:HEIGHT)*scale)};
    AdjustWindowRect(&rect,style,FALSE);
    if (RegisterClassW(&wc)) {
        panel = CreateWindowW(wc.lpszClassName,L"Rugir Live",style,
            work.left+(avail_w-rect.right+rect.left)/2,work.top+(avail_h-rect.bottom+rect.top)/2,
            rect.right-rect.left,rect.bottom-rect.top,
            NULL,NULL,wc.hInstance,NULL);
    }
    SetEvent(ready);
    if (!panel) return 1;
    label_font = font(16,600,L"Segoe UI");
    title = font(24,800,L"Segoe UI");
    digits = font(104,700,L"Consolas");
    compact_digits = font(88,700,L"Consolas");
    tab_font = font(14,600,L"Segoe UI");
    SetTimer(panel,1,30,NULL);
    ShowWindow(panel,SW_SHOW);
    MSG msg;
    while (GetMessageW(&msg,NULL,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    InterlockedExchange(&keys,-1);
    DeleteObject(label_font);
    DeleteObject(title);
    DeleteObject(digits);
    DeleteObject(compact_digits);
    DeleteObject(tab_font);
    return 0;
}

#ifdef RUGIR_BLOOD_UI
#include "dashboard.h"
#endif

void rugir_live_close(void) {
    if (device) {
        waveOutReset(device);
        for (int i=0; i<BLOCKS; ++i)
            if (queue[i].dwFlags & WHDR_PREPARED)
                waveOutUnprepareHeader(device,&queue[i],sizeof(WAVEHDR));
        waveOutClose(device);
    }
    if (ui) {
        if (panel && read_state(&keys)>=0) PostMessageW(panel,WM_CLOSE,0,0);
        WaitForSingleObject(ui,INFINITE);
        CloseHandle(ui);
    }
    close_writer();
    if (client) close_shared();
    if (ready) CloseHandle(ready);
    if (completed) CloseHandle(completed);
}

void rugir_live_add(uint64_t slot, const uint8_t *name, size_t length, double limit) {
    if (engine_count>=MAX_ENGINES || slot<1 || slot>=sizeof(tabs)/sizeof(tabs[0])) return;
    int i=engine_count++;
    engines[i].slot=(int)slot;
    engines[i].redline=(int)limit;
    MultiByteToWideChar(CP_UTF8,0,(const char *)name,(int)length,engines[i].name,128);
}

int32_t rugir_live_open(uint64_t initial) {
    WAVEFORMATEX fmt = {WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
    if (initial>=(uint64_t)engine_count) return 1;
    current=requested=(LONG)initial;
    position=automatic=room=0;
    reset_faders();
    for (int i=0; i<BANDS+2; ++i) readings[i]=-1000;
    completed = CreateEventW(NULL,FALSE,FALSE,NULL);
    ready = CreateEventW(NULL,FALSE,FALSE,NULL);
    if (!completed || !ready) goto fail;
    if (GetEnvironmentVariableA("RUGIR_WINMM",NULL,0) || !open_shared()) {
        if (waveOutOpen(&device,WAVE_MAPPER,&fmt,(DWORD_PTR)completed,0,CALLBACK_EVENT)) goto fail;
        for (int i=0; i<BLOCKS; ++i) {
            queue[i].lpData = (LPSTR)buffers[i];
            queue[i].dwBufferLength = sizeof(buffers[i]);
            if (waveOutPrepareHeader(device,&queue[i],sizeof(WAVEHDR))) goto fail;
        }
    }
    prepare_writer();
#ifdef RUGIR_BLOOD_UI
    InterlockedExchange(&wide,1);
    InterlockedExchange(&dash_ready,1);
#else
    ui = CreateThread(NULL,0,dashboard,NULL,0,NULL);
    if (!ui || WaitForSingleObject(ready,INFINITE)!=WAIT_OBJECT_0 || !panel) goto fail;
#endif
    return 0;
fail:
    rugir_live_close();
    return 1;
}

int32_t rugir_live_band(void) {
#ifdef RUGIR_BLOOD_UI
    return read_state(&spec.band);
#else
    return 0;
#endif
}

int32_t rugir_live_input(void) {
#ifdef RUGIR_BLOOD_UI
    if (read_state(&dash_stop)) return -1;
#endif
    LONG state = read_state(&keys);
    if (state<0) return -1;
    LONG held=(state & 24) ? 4 : (state & 6) ? 2 : (state & 1);
    LONG engine=read_state(&requested);
    // Hundred millions carry the high digit of the engine index.
    // Decimal fields shared with selected_block: quickshift override, room, auto, clutch, view, engine, shift, pedal.
    return 10000000*read_state(&quick_override[engine])+1000000*read_state(&room)+100000*read_state(&automatic)+((state & 32) ? 10000 : 0)+1000*read_state(&position)
        +100000000*(engine/10)+100*(engine%10)+10*InterlockedExchange(&pending,0)+held;
}

int32_t rugir_live_write(const double *pcm, size_t count, const double *monitor, size_t monitor_count,
                         const double *stems, size_t stem_count,
                         double speed, double plate, bool cut,
                         uint64_t selected, double velocity, double demand, int32_t status, uint64_t active) {
    if (count!=SAMPLES || monitor_count!=count || stem_count!=SAMPLES*FADERS || active>=(uint64_t)engine_count) return 1;
#ifdef RUGIR_BLOOD_UI
    spec_capture(pcm);
#endif
    record_audio(pcm,stems);
    static double gain;
    double target = read_state(&volume)*0.01;
    float output[SAMPLES];
    for (size_t i=0; i<count; i+=2) {
        gain += 0.004*(target-gain);
        output[i]=(float)(monitor[i]*gain);
        output[i+1]=(float)(monitor[i+1]*gain);
    }
    if (!(client ? write_shared(output) : write_legacy(output))) return 1;
    InterlockedExchange(&rpm,(LONG)(speed+0.5));
    InterlockedExchange(&throttle,(LONG)(plate*100+0.5));
    InterlockedExchange(&limiting,cut);
    InterlockedExchange(&gear,(LONG)selected);
    InterlockedExchange(&kmh,(LONG)(velocity+0.5));
    InterlockedExchange(&load,(LONG)(demand*100+0.5));
    InterlockedExchange(&drive_state,status);
    InterlockedExchange(&current,(LONG)active);
    return 0;
}
#else
void rugir_live_add(uint64_t slot, const uint8_t *name, size_t length, double limit) {
    (void)slot; (void)name; (void)length; (void)limit;
}
int32_t rugir_live_open(uint64_t initial) {
    (void)initial;
    return -1;
}
void rugir_live_oval(double x,double y,uint64_t lap) { (void)x; (void)y; (void)lap; }
void rugir_live_close(void) {}
int32_t rugir_live_fader(uint64_t index) { (void)index; return 100; }
void rugir_live_meter(const double *levels,size_t count) { (void)levels; (void)count; }
int32_t rugir_live_fly(int32_t index) { (void)index; return 0; }
int32_t rugir_live_panel(const double *v,size_t n) { (void)v; (void)n; return 0; }
int32_t rugir_live_band(void) { return 0; }
int32_t rugir_live_input(void) { return -1; }
int32_t rugir_live_write(const double *pcm, size_t count, const double *monitor, size_t monitor_count,
                         const double *stems, size_t stem_count,
                         double speed, double plate, bool cut,
                         uint64_t selected, double velocity, double demand, int32_t status, uint64_t active) {
    (void)monitor; (void)monitor_count; (void)stems; (void)stem_count;
    (void)selected; (void)velocity; (void)demand; (void)status; (void)active;
    (void)pcm; (void)count; (void)speed; (void)plate; (void)cut;
    return 1;
}
#endif
