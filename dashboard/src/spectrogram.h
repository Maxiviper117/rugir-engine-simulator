// The audio producer never waits for analysis. Only the window thread
// consumes queued 10 ms blocks and updates the scrolling bitmap.
enum { SPEC_BLOCKS=32, SPEC_FRAMES=4096, SPEC_COLS=500, SPEC_ROWS=504 };
static struct {
    HWND hwnd;
    HFONT text, heading;
    volatile LONG enabled, head, tail;
    double blocks[SPEC_BLOCKS][SAMPLES], history[2*SPEC_FRAMES];
    DWORD pixels[SPEC_ROWS][SPEC_COLS], palette[256];
    bool paused;
    POINT cursor;
} spec;

static void spec_capture(const double *pcm) {
    if (!read_state(&spec.enabled)) return;
    LONG head=read_state(&spec.head), next=(head+1)%SPEC_BLOCKS;
    if (next==read_state(&spec.tail)) return;
    memcpy(spec.blocks[head],pcm,sizeof spec.blocks[head]);
    InterlockedExchange(&spec.head,next);
}

// A 960-frame hop gives 50 columns per second at 48 kHz.
bool rugir_dash_frame(double *dst,size_t count) {
    if (!spec.hwnd || spec.paused || count!=2*SPEC_FRAMES) return false;
    LONG tail=read_state(&spec.tail);
    if ((read_state(&spec.head)-tail+SPEC_BLOCKS)%SPEC_BLOCKS<2) return false;
    size_t keep=2*SPEC_FRAMES-2*SAMPLES;
    memmove(spec.history,spec.history+2*SAMPLES,keep*sizeof(double));
    for (int i=0;i<2;i++) {
        memcpy(spec.history+keep+i*SAMPLES,spec.blocks[tail],sizeof spec.blocks[tail]);
        tail=(tail+1)%SPEC_BLOCKS;
    }
    InterlockedExchange(&spec.tail,tail);
    memcpy(dst,spec.history,sizeof spec.history);
    return true;
}

static void spec_clear(void) {
    InterlockedExchange(&spec.tail,read_state(&spec.head));
    memset(spec.history,0,sizeof spec.history);
    memset(spec.pixels,0,sizeof spec.pixels);
}

static void spec_palette(void) {
    const DWORD stops[]={0x0b111b,0x172849,0x26558a,0x159698,0x55dfb5,0xf7df86,0xff7136,0xfff8dc};
    for (int i=0;i<256;i++) {
        double t=i*7.0/255.0;
        int k=i==255 ? 6 : (int)t;
        DWORD color=0;
        for (int shift=0;shift<=16;shift+=8) {
            int a=(stops[k]>>shift)&255, b=(stops[k+1]>>shift)&255;
            color|=(DWORD)lround(a+(b-a)*(t-k))<<shift;
        }
        spec.palette[i]=color;
    }
}

void rugir_dash_column(const double *power,size_t count) {
    if (!spec.hwnd || spec.paused || count!=SPEC_FRAMES/2) return;
    // Nine octaves, 32 Hz to 16.384 kHz. Interpolate at low frequencies
    // and retain the strongest bin per row where several bins fit.
    double bin=32.0*SPEC_FRAMES/48000.0;
    for (int i=0;i<SPEC_ROWS;i++) {
        double next=bin*exp2(9.0/SPEC_ROWS);
        int k=(int)bin;
        double p=power[k]+(bin-k)*(power[k+1]-power[k]);
        for (int j=k+1;j<next;j++) p=fmax(p,power[j]);
        int level=(int)lround((90.0+10.0*log10(fmax(p,1e-9)))*255.0/90.0);
        DWORD *row=spec.pixels[SPEC_ROWS-1-i];
        memmove(row,row+1,(SPEC_COLS-1)*sizeof(DWORD));
        row[SPEC_COLS-1]=spec.palette[level>255 ? 255 : level];
        bin=next;
    }
    InvalidateRect(spec.hwnd,NULL,FALSE);
}

static void spec_draw(HWND w,HDC target) {
    RECT r;
    GetClientRect(w,&r);
    int width=r.right, height=r.bottom;
    int x=78,y=82,bw=width-x-28,bh=height-y-66;
    if (bw<=0 || bh<=0) return;
    HDC dc=CreateCompatibleDC(target);
    HBITMAP bmp=CreateCompatibleBitmap(target,width,height);
    HGDIOBJ old=SelectObject(dc,bmp);
    SetBkMode(dc,TRANSPARENT);
    fill(dc,0,0,width,height,RGB(15,20,26));
    label(dc,24,16,spec.heading,orange,L"RUGIR");
    label(dc,119,21,spec.text,white,L"MASTER   /   SPECTROGRAM");
    label(dc,24,49,spec.text,muted,L"48 kHz     /     4096 FFT     /     Hann     /     Stereo");
    label(dc,width-108,19,spec.text,spec.paused ? orange : RGB(80,221,192),spec.paused ? L"PAUSED" : L"LIVE");
    for (int i=0;i<192;i++) {
        DWORD b=spec.palette[i*255/191];
        fill(dc,width-278+i,53,1,8,RGB(b>>16,(b>>8)&255,b&255));
    }
    label(dc,width-317,48,spec.text,muted,L"-90");
    label(dc,width-77,48,spec.text,muted,L"0 dBFS");
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),SPEC_COLS,-SPEC_ROWS,1,32,BI_RGB};
    StretchDIBits(dc,x,y,bw,bh,0,0,SPEC_COLS,SPEC_ROWS,spec.pixels,&bi,DIB_RGB_COLORS,SRCCOPY);
    wchar_t text[100];
    for (int i=0;i<=9;i++) {
        int py=y+bh-MulDiv(i,bh,9);
        swprintf(text,100,L"%d",32<<i);
        SetTextAlign(dc,TA_RIGHT);
        label(dc,x-12,py-9,spec.text,muted,text);
        fill(dc,x-7,py,7,1,muted);
    }
    SetTextAlign(dc,TA_CENTER);
    for (int i=0;i<=10;i+=2) {
        swprintf(text,100,L"-%d s",10-i);
        label(dc,x+MulDiv(i,bw,10),y+bh+8,spec.text,muted,i==10 ? L"0 s" : text);
    }
    SetTextAlign(dc,TA_LEFT);
    label(dc,24,height-28,spec.text,muted,spec.paused ? L"Click to resume     /     Esc to close" : L"Click to freeze     /     Esc to close");
    if (spec.cursor.x>=x && spec.cursor.x<x+bw && spec.cursor.y>=y && spec.cursor.y<y+bh) {
        double hz=32.0*exp2(9.0*(y+bh-spec.cursor.y)/bh);
        swprintf(text,100,L"%.0f Hz     /     -%.2f s",hz,10.0*(x+bw-spec.cursor.x)/bw);
        fill(dc,x,spec.cursor.y,bw,1,white);
        fill(dc,spec.cursor.x,y,1,bh,white);
    } else swprintf(text,100,L"Frequency (Hz)     /     Time (s)");
    SetTextAlign(dc,TA_RIGHT);
    label(dc,width-28,height-28,spec.text,white,text);
    BitBlt(target,0,0,width,height,dc,0,0,SRCCOPY);
    SelectObject(dc,old);
    DeleteObject(bmp);
    DeleteDC(dc);
}

static LRESULT CALLBACK spec_events(HWND w,UINT msg,WPARAM key,LPARAM data) {
    switch (msg) {
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)data)->ptMinTrackSize=(POINT){690,410};
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(w,&ps);
        spec_draw(w,dc);
        EndPaint(w,&ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT track_mouse={sizeof(TRACKMOUSEEVENT),TME_LEAVE,w,0};
        TrackMouseEvent(&track_mouse);
        spec.cursor=(POINT){(short)LOWORD(data),(short)HIWORD(data)};
        InvalidateRect(w,NULL,FALSE);
        return 0;
    }
    case WM_MOUSELEAVE:
        spec.cursor=(POINT){0,0};
        InvalidateRect(w,NULL,FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        spec.paused=!spec.paused;
        if (!spec.paused) spec_clear();
        InterlockedExchange(&spec.enabled,!spec.paused);
        InvalidateRect(w,NULL,FALSE);
        return 0;
    case WM_KEYDOWN:
        if (key==VK_ESCAPE || key==VK_F2) {
            if (!(data&(1L<<30))) DestroyWindow(w);
            return 0;
        }
        return events(w,msg,key,data);
    case WM_KEYUP:
    case WM_KILLFOCUS: return events(w,msg,key,data);
    case WM_DESTROY:
        InterlockedExchange(&spec.enabled,0);
        spec.hwnd=NULL;
        DeleteObject(spec.text);
        DeleteObject(spec.heading);
        return 0;
    }
    return DefWindowProcW(w,msg,key,data);
}

static void spec_toggle(void) {
    if (spec.hwnd) {DestroyWindow(spec.hwnd); return;}
    WNDCLASSW wc={0};
    wc.hInstance=GetModuleHandleW(NULL);
    wc.lpfnWndProc=spec_events;
    wc.lpszClassName=L"RugirSpectrum";
    wc.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32515));
    wc.style=CS_HREDRAW|CS_VREDRAW;
    if (!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return;
    spec.hwnd=CreateWindowW(wc.lpszClassName,L"Rugir  /  Live spectrogram",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,1024,640,NULL,NULL,wc.hInstance,NULL);
    if (!spec.hwnd) return;
    spec.text=font(14,600,L"Segoe UI");
    spec.heading=font(24,800,L"Segoe UI");
    spec.paused=false;
    spec.cursor=(POINT){0,0};
    spec_palette();
    spec_clear();
    InterlockedExchange(&spec.enabled,1);
    ShowWindow(spec.hwnd,SW_SHOWNOACTIVATE);
}
