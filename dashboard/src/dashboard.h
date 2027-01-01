#pragma once
#include "spectrogram.h"
// Only the Blood window thread polls controls and reads this snapshot.
// Audio publication keeps using the existing atomics and try-lock.
static volatile LONG dash_ready, dash_stop, dash_done;
static int32_t snapshot[288];
static bool library_open;

// Slot IDs stay stable even when a preset fails to load. Only the host
// translates them to the packed input's zero-based selection index.
void rugir_dash_library(int32_t slot) {
    if (!read_state(&dash_ready)) return;
    if (slot==0) {library_open=!library_open; return;}
    for (int i=0;i<engine_count;i++) {
        if (engines[i].slot==slot) {
            InterlockedExchange(&fly_remaining,0);
            InterlockedExchange(&requested,i);
            library_open=false;
            return;
        }
    }
}
// Explorer shortcuts may supply a different working directory.
bool rugir_dash_prepare(void) {
    wchar_t path[32768];
    DWORD n=GetModuleFileNameW(NULL,path,32768);
    if (!n || n>=32768) return false;
    while (n && path[n-1]!=L'\\') --n;
    path[n]=0;
    return n && SetCurrentDirectoryW(path);
}

void rugir_dash_stop(void) {
    InterlockedExchange(&dash_stop,1);
    if (spec.hwnd) DestroyWindow(spec.hwnd);
}
void rugir_dash_done(void) { InterlockedExchange(&dash_done,1); }

int32_t rugir_dash_get(uint64_t i) {
    return i<288 ? snapshot[i] : 0;
}

void rugir_dash_press(int32_t code) {
    if (!read_state(&dash_ready)) return;
    if (code>=420 && code<=438) {
        if (code==438) { InterlockedExchange(&fly_remaining,0); return; }
        if (read_state(&fly_remaining)) return;
        int limit=engines[read_state(&current)].redline;
        if (code<432) {
            int i=(code-420)/2;
            int step[]={5,250,100,10,5,2};
            int lo[]={20,1000,200,20,-20,0}, hi[]={360,limit,3000,400,45,40};
            int v=read_state(&fly_settings[i]);
            if (i==1 && v>limit) v=limit;
            v+=(code%2 ? 1 : -1)*step[i];
            InterlockedExchange(&fly_settings[i],v<lo[i]?lo[i]:v>hi[i]?hi[i]:v);
        } else if (code<436) {
            InterlockedXor(&fly_settings[6+code-432],1);
        } else if (code==436) {
            for (int i=0;i<10;i++) {
                LONG v=read_state(&fly_settings[i]);
                InterlockedExchange(&fly_run[i],i==1 && v>limit ? limit:v);
            }
            InterlockedExchange(&fly_remaining,650);
        } else {
            LONG defaults[]=PASS_DEFAULTS;
            for (int i=0;i<10;i++) InterlockedExchange(&fly_settings[i],defaults[i]);
        }
    }
    else if (code==VK_F2) spec_toggle();
    else if (code>=300 && code<305) InterlockedExchange(&position,code-300);
    else if (code>=310 && code<314) {InterlockedExchange(&fly_remaining,0); InterlockedExchange(&room,code-310);}
    else if (code>=400 && code<414) {
        int i=(code-400)/2;
        LONG v=read_state(&faders[i])+(code%2 ? 10 : -10);
        InterlockedExchange(&faders[i],v<0 ? 0 : v>100 ? 100 : v);
    } else if (code>0 && code<256 && code!=VK_ESCAPE) events(NULL,WM_KEYDOWN,code,0);
}

// Route key transitions on the window thread. Short shifts must survive
// between redraws, and releasing focus must release held pedals immediately.
#include <commctrl.h>
static bool attached, quit_requested;
static LRESULT CALLBACK drive_keys(HWND w, UINT msg, WPARAM key, LPARAM data,
                                   UINT_PTR id, DWORD_PTR context) {
    (void)context;
    if (msg==WM_NCDESTROY) {
        RemoveWindowSubclass(w,drive_keys,id);
        attached=false;
    } else if (msg==WM_KILLFOCUS) {
        events(w,msg,key,data);
    } else if (msg==WM_KEYDOWN || msg==WM_KEYUP) {
        if (key==VK_F2) {
            if (msg==WM_KEYDOWN && !(data&(1L<<30))) rugir_dash_press(VK_F2);
            return 0;
        }
        if (key==VK_ESCAPE) {
            if (msg==WM_KEYDOWN && !(data&(1L<<30))) {
                if (library_open) library_open=false;
                else quit_requested=true;
            }
            return 0;
        }
        if (key!=VK_RETURN && key!=VK_TAB && key!=VK_LEFT && key!=VK_RIGHT)
            return events(w,msg,key,data);
    }
    return DefSubclassProc(w,msg,key,data);
}

static BOOL CALLBACK connect_window(HWND w, LPARAM unused) {
    (void)unused;
    if (w!=spec.hwnd && IsWindowVisible(w) && !GetWindow(w,GW_OWNER))
        attached=SetWindowSubclass(w,drive_keys,1,0)!=0;
    return !attached;
}

int32_t rugir_dash_poll(void) {
    if (read_state(&dash_done) || quit_requested) return -1;
    if (!read_state(&dash_ready)) return 0;
    if (!attached) EnumThreadWindows(GetCurrentThreadId(),connect_window,0);
    int a=read_state(&current);
    LONG values[]={read_state(&rpm),engines[a].redline,engines[a].slot,read_state(&gear),
        read_state(&kmh),read_state(&throttle),read_state(&load),read_state(&volume),
        read_state(&position),read_state(&room),read_state(&automatic),read_state(&limiting),
        read_state(&queue_ms),read_state(&underruns),read_state(&recording)==RECORD_ON,
        (engines[a].slot==8)!=read_state(&quick_override[a])};
    memcpy(snapshot,values,sizeof values);
    for (int i=0;i<FADERS;i++) snapshot[16+i]=read_state(&faders[i]);
    snapshot[23]=read_state(&orbit);
    snapshot[50]=read_state(&street);
    snapshot[51]=spec.hwnd!=NULL;
    for (int i=0;i<BANDS+2;i++) snapshot[24+i]=read_state(&readings[i])/10;
    snapshot[52]=library_open;
    for (int i=0;i<10;i++) snapshot[266+i]=read_state(&fly_settings[i]);
    if (snapshot[267]>engines[a].redline) snapshot[267]=engines[a].redline;
    snapshot[276]=read_state(&fly_remaining);
    if (snapshot[276]) snapshot[9]=3;
    for (int i=0;i<engine_count;i++) snapshot[252+engines[i].slot]=engines[i].redline;
    AcquireSRWLockShared(&dyno_lock);
    for (int i=0;i<TELEMETRY;i++) snapshot[64+i]=(int32_t)lround(telemetry[i]);
    ReleaseSRWLockShared(&dyno_lock);
    return 1;
}
