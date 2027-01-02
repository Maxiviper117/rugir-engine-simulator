// Dashboard telemetry from src/coupled/analysis/dyno.blood. Never wait for the UI on
// the audio thread. All plotting and history scrolling stay on the UI.
enum { TELEMETRY=188, COLUMNS=86, ORDERS=12 };
static SRWLOCK dyno_lock=SRWLOCK_INIT;
static double telemetry[TELEMETRY];
static volatile LONG dyno_view,action,window_open,bonnet,street,orbit;
static int plot_engine=-1;
static double curve[2][COLUMNS], cylinders[16];
static COLORREF spectrum[ORDERS][COLUMNS];

int32_t rugir_live_panel(const double *values,size_t count) {
    if (count==TELEMETRY && TryAcquireSRWLockExclusive(&dyno_lock)) {
        memcpy(telemetry,values,sizeof telemetry);
        ReleaseSRWLockExclusive(&dyno_lock);
    }
    return InterlockedExchange(&action,0)+100*(read_state(&wide)||read_state(&dyno_view))
        +1000*((read_state(&keys)&64)!=0)+10000*read_state(&window_open)
        +100000*read_state(&bonnet)+1000000*read_state(&street)+10000000*read_state(&orbit);
}

static int dash_action(WPARAM key) {
    switch (key) {
    case 'I': return 1;
    case 'J': return 2;
    case 'P': return 3;
    case 'F': return 4;
    case 'H': return 5;
    case VK_PRIOR: return 6;
    case VK_NEXT: return 7;
    case VK_OEM_PERIOD: return 8;
    case VK_OEM_COMMA: return 9;
    default: return 0;
    }
}

static int scale_bar(double level,int height) {
    return (int)(fmin(1.0,fmax(0.0,level))*height+0.5);
}

static void draw_dyno(HDC dc,const double *v,int engine,int limit) {
    const COLORREF teal=RGB(80,209,183);
    wchar_t t[100];
    if (plot_engine!=engine) {
        plot_engine=engine;
        memset(curve,0,sizeof curve);
        memset(cylinders,0,sizeof cylinders);
        memset(spectrum,0,sizeof spectrum);
    }
    fill(dc,660,20,1,wide?545:HEIGHT-42,track);
    label(dc,687,20,title,white,L"DYNO");
    label(dc,923,24,tab_font,muted,wide?L"D   Clear plot":L"D   Mixer");
    fill(dc,687,58,346,1,track);
    swprintf(t,100,L"%.0f Nm",v[0]);
    label(dc,687,67,title,teal,t);
    swprintf(t,100,L"%.0f hp",v[1]);
    label(dc,863,67,title,orange,t);
    int column=scale_bar(v[15]/limit,COLUMNS-1);
    if (v[0]>0 && read_state(&throttle)>5) {
        curve[0][column]=v[0];
        curve[1][column]=v[1];
    }
    for (int i=0;i<4;i++) fill(dc,687,102+24*i,344,1,track);
    fill(dc,687+column*4,102,1,73,muted);
    for (int k=0;k<2;k++) {
        int last=-1;
        for (int i=0;i<COLUMNS;i++) {
            if (!curve[k][i]) {last=-1;continue;}
            int y=174-scale_bar(curve[k][i]/700.0,72);
            if (last<0) last=y;
            fill(dc,687+4*i,y<last?y:last,4,abs(last-y)+2,k?orange:teal);
            last=y;
        }
    }
    swprintf(t,100,L"0                         RPM                         %d",limit);
    label(dc,687,177,tab_font,muted,t);
    swprintf(t,100,L"MAP  %.0f kPa      EGT  %.0f C     AFR  %.1f",v[2],v[3],v[4]);
    label(dc,687,201,tab_font,white,t);
    swprintf(t,100,L"Spark  %.1f deg     Trim  %+.0f     Warm  %.0f%%",v[5],v[14],v[13]);
    label(dc,687,221,tab_font,muted,t);
    label(dc,687,251,tab_font,white,L"CYL 1   /   720 deg");
    label(dc,888,251,tab_font,white,L"FIRING ORDER");
    double peak=0;
    for (int i=0;i<144;i++) peak=fmax(peak,v[32+i]);
    for (int i=0;i<144;i++) {
        int h=scale_bar(v[32+i]/fmax(10,peak),56);
        fill(dc,687+i,331-h,1,h,teal);
    }
    swprintf(t,100,L"%.1f bar",peak);
    label(dc,778,314,tab_font,muted,t);
    int n=(int)v[8];
    for (int i=0;i<n && i<16;i++) {
        cylinders[i]=fmax(v[16+i],0.88*cylinders[i]);
        int h=scale_bar(cylinders[i]/100.0,56);
        int w=144/n;
        fill(dc,888+i*w,275,w-2,56,track);
        fill(dc,888+i*w,331-h,w-2,h,orange);
    }
    fill(dc,687,331,344,1,track);
    label(dc,687,346,tab_font,muted,L"CRANK ORDERS    12x to 1x       TIME  >");
    for (int j=0;j<ORDERS;j++) {
        COLORREF *row=spectrum[j];
        memmove(row,row+1,(COLUMNS-1)*sizeof(*row));
        int a=scale_bar((20.0*log10(fmax(0.0001,v[176+j]))+65)/60,255);
        row[COLUMNS-1]=RGB(17+a*9/10,23+a*6/10,27+(255-abs(2*a-255))/2);
        for (int i=0;i<COLUMNS;i++) fill(dc,687+4*i,369+(11-j)*6,4,6,row[i]);
    }
    if (read_state(&gear)) swprintf(t,100,L"N   Neutral to load the dyno");
    else if (v[7]>0) swprintf(t,100,L"H   Hold %.0f rpm     PgUp / PgDn   Target",v[7]);
    else swprintf(t,100,L"H   Hold RPM     PgUp / PgDn   Load %.0f%%",v[6]);
    label(dc,687,452,tab_font,teal,t);
    if (wide) {
        label(dc,687,482,tab_font,white,L"Hold W to pull against the dyno brake");
        label(dc,687,509,tab_font,white,L", / .   Retard or advance spark by 1 deg");
        label(dc,687,539,tab_font,muted,L"Torque & hp vs RPM    /    0 to 700");
        return;
    }
    label(dc,687,476,tab_font,white,L"I   Ignition     J   Cold start     Z   Launch");
    swprintf(t,100,L"P   Sport %ls     F   Misfire %ls      , / .   Spark",v[10]?L"ON":L"off",v[11]?L"ON":L"off");
    label(dc,687,498,tab_font,white,t);
    label(dc,687,520,tab_font,white,L"X   Window    O   Bonnet    T   Street    U   Orbit");
    swprintf(t,100,L"Window %ls    Bonnet %ls    Roadside %ls",read_state(&window_open)?L"open":L"shut",
        read_state(&bonnet)?L"up":L"down",read_state(&street)?L"on":L"off");
    label(dc,687,542,tab_font,muted,t);
}

static void draw_controls(HDC dc,const double *v) {
    const wchar_t *names[]={L"I   Ignition",L"J   Cold start",L"Z   Launch",L"P   Sport",L"F   Misfire",
                            L"X   Window",L"O   Bonnet",L"T   Roadside",L"U   Orbit"};
    bool on[]={v[9]==0,v[13]<100,v[12]!=0,v[10]!=0,v[11]!=0,window_open,bonnet,street,orbit};
    fill(dc,28,643,1444,1,track);
    for (int i=0;i<9;i++) {
        int x=28+i*162;
        COLORREF color=on[i]?(i==4?red:RGB(80,209,183)):muted;
        fill(dc,x,665,145,52,RGB(29,34,39));
        fill(dc,x,665,3,52,color);
        label(dc,x+12,680,label_font,on[i]?white:muted,names[i]);
    }
}
