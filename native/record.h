// LiveHost WAV sink. The producer copies the Blood mix and dry stereo
// stems into fixed slots. Only the consumer touches the filesystem.
enum { TRACKS=FADERS+1, RING=128 };
enum { RECORD_IDLE, RECORD_ON, RECORD_DRAIN, RECORD_ERROR };
static const RECT record_button={687,584,1032,624};
static HANDLE writer,wake;
static volatile LONG recording=RECORD_IDLE, produced, consumed, quitting, record_blocks;
static float audio_ring[RING][TRACKS][SAMPLES];

static bool wav_header(FILE *f,uint32_t frames) {
    // Windows is little-endian. IEEE float stereo with a fact chunk.
    uint32_t bytes=frames*8;
    uint32_t words[]={
        0x46464952,48+bytes,0x45564157,0x20746d66,16,
        (2u<<16)|3,48000,384000,(32u<<16)|8,
        0x74636166,4,frames,0x61746164,bytes
    };
    return fseek(f,0,SEEK_SET)==0 && fwrite(words,sizeof(words),1,f)==1;
}

static bool create_take(FILE **files) {
    static const wchar_t *names[TRACKS]={L"master",L"exhaust",L"intake",L"mechanical",
        L"gearbox",L"differential",L"road",L"environment"};
    SYSTEMTIME t;
    GetLocalTime(&t);
    if (!CreateDirectoryW(L"results",NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    wchar_t dir[128],path[180];
    swprintf(dir,128,L"results/live-%04u%02u%02u-%02u%02u%02u-%03u-%lu",
        t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId());
    if (!CreateDirectoryW(dir,NULL)) return false;
    for (int i=0; i<TRACKS; ++i) {
        swprintf(path,180,L"%ls/%ls.wav",dir,names[i]);
        files[i]=_wfopen(path,L"wb");
        if (!files[i] || !wav_header(files[i],0)) return false;
    }
    return true;
}

static bool finish_take(FILE **files,uint32_t frames) {
    bool ok=true;
    for (int i=0; i<TRACKS; ++i) {
        if (!files[i]) continue;
        if (!wav_header(files[i],frames)) ok=false;
        if (fclose(files[i])!=0) ok=false;
        files[i]=NULL;
    }
    return ok;
}

static DWORD WINAPI save_audio(void *unused) {
    (void)unused;
    FILE *files[TRACKS]={0};
    uint32_t frames=0;
    for (;;) {
        WaitForSingleObject(wake,INFINITE);
        for (;;) {
            LONG closing=read_state(&quitting);
            LONG state=read_state(&recording);
            LONG tail=read_state(&consumed);
            LONG head=read_state(&produced);
            if (state==RECORD_ERROR || tail==head) {
                if (state==RECORD_DRAIN || state==RECORD_ERROR || closing) {
                    bool ok=finish_take(files,frames);
                    frames=0;
                    if (!ok) InterlockedExchange(&recording,RECORD_ERROR);
                    else InterlockedCompareExchange(&recording,RECORD_IDLE,RECORD_DRAIN);
                    if (closing) return 0;
                }
                break;
            }
            bool ok=files[0] || create_take(files);
            for (int i=0; ok && i<TRACKS; ++i) {
                ok=fwrite(audio_ring[tail][i],sizeof(float),SAMPLES,files[i])==SAMPLES;
            }
            if (ok) {
                frames+=FRAMES;
                InterlockedExchange(&consumed,(tail+1)%RING);
                InterlockedIncrement(&record_blocks);
                // Finalize before exceeding the RIFF size field.
                if (frames>=536000000) InterlockedCompareExchange(&recording,RECORD_DRAIN,RECORD_ON);
            } else {
                InterlockedExchange(&recording,RECORD_ERROR);
            }
        }
    }
}

static void prepare_writer(void) {
    wake=CreateEventW(NULL,FALSE,FALSE,NULL);
    if (wake) writer=CreateThread(NULL,0,save_audio,NULL,0,NULL);
    if (!writer) InterlockedExchange(&recording,RECORD_ERROR);
}

static void close_writer(void) {
    if (writer) {
        InterlockedExchange(&quitting,1);
        SetEvent(wake);
        WaitForSingleObject(writer,INFINITE);
        CloseHandle(writer);
    }
    if (wake) CloseHandle(wake);
}

// Toggle requests are consumed on a block boundary, so stop never races
// an in-progress copy. A full ring fails visibly instead of dropping audio.
static volatile LONG record_request;
static void record_audio(const double *mix,const double *stems) {
    if (InterlockedExchange(&record_request,0)) {
        if (read_state(&recording)==RECORD_IDLE) {
            InterlockedExchange(&record_blocks,0);
            InterlockedExchange(&recording,RECORD_ON);
        } else if (InterlockedCompareExchange(&recording,RECORD_DRAIN,RECORD_ON)==RECORD_ON) {
            SetEvent(wake);
        }
    }
    if (read_state(&recording)!=RECORD_ON) return;
    LONG head=read_state(&produced);
    LONG next=(head+1)%RING;
    if (next==read_state(&consumed)) {
        InterlockedExchange(&recording,RECORD_ERROR);
    } else {
        for (int i=0; i<SAMPLES; ++i) audio_ring[head][0][i]=(float)mix[i];
        for (int f=0; f<FRAMES; ++f) {
            for (int i=0; i<FADERS; ++i) {
                int offset=2*(FADERS*f+i);
                audio_ring[head][i+1][2*f]=(float)stems[offset];
                audio_ring[head][i+1][2*f+1]=(float)stems[offset+1];
            }
        }
        InterlockedExchange(&produced,next);
    }
    SetEvent(wake);
}

static void draw_recorder(HDC dc) {
    wchar_t text[72];
    LONG state=read_state(&recording);
    LONG seconds=read_state(&record_blocks)/100;
    if (state==RECORD_ON) swprintf(text,72,L"R   STOP     %02ld:%02ld     /     8 WAV",seconds/60,seconds%60);
    else if (state==RECORD_DRAIN) swprintf(text,72,L"SAVING");
    else if (state==RECORD_ERROR) swprintf(text,72,L"RECORDING ERROR   /   CHECK DISK");
    else swprintf(text,72,L"R   RECORD MASTER + STEMS");
    RECT r=record_button;
    fill(dc,r.left,r.top,r.right-r.left,r.bottom-r.top,state==RECORD_ON ? red : track);
    SetTextColor(dc,state==RECORD_ON ? RGB(17,21,25) : state==RECORD_ERROR ? red : white);
    DrawTextW(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
