/* Mod 036. Pace the DirectDraw swap rather than modifying the game's
   clock. All deadlines use integer QPC ticks. Long frames reset the
   schedule so loads and time spent in the book never cause a burst. */
enum { LIMIT_COUNT=6 };
static const int frameRates[LIMIT_COUNT]={30,45,60,100,230,0};
static int frameLimiter,frameIndex;
static LONGLONG nextFrame;

static void setFrameIndex(int index) {
    if (index<0 || index>=LIMIT_COUNT) return;
    frameIndex=index;
    nextFrame=0;
}

static void paceFrame(int fps) {
    static LARGE_INTEGER frequency;
    static HANDLE timer;
    LARGE_INTEGER now;
    if (!fps) return;
    if (!frequency.QuadPart) {
        if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart<=0) return;
        /* Wine implements relative waitable timers. On older Windows the
           HIGH_RESOLUTION flag (2) may not be supported. */
        timer=CreateWaitableTimerExW(NULL,NULL,2,TIMER_MODIFY_STATE|SYNCHRONIZE);
        if (!timer) timer=CreateWaitableTimerW(NULL,FALSE,NULL);
    }
    LONGLONG step=(frequency.QuadPart+fps/2)/fps;
    if (!QueryPerformanceCounter(&now)) return;
    if (nextFrame<=0 || now.QuadPart-nextFrame>step/2 || nextFrame-now.QuadPart>2*step)
        nextFrame=now.QuadPart;
    LONGLONG left=nextFrame-now.QuadPart;
    if (left>0) {
        LARGE_INTEGER due;
        due.QuadPart=-(left*10000000/frequency.QuadPart+1);
        if (!timer || !SetWaitableTimer(timer,&due,0,NULL,NULL,FALSE) ||
            WaitForSingleObject(timer,100)==WAIT_FAILED) {
            Sleep((DWORD)((left*1000+frequency.QuadPart-1)/frequency.QuadPart));
        }
    }
    nextFrame+=step;
}
static HRESULT flipFrame(Surf *s,Surf *alt,DWORD flags) {
    static int vsyncOnly;
    if (frameLimiter) paceFrame(frameRates[frameIndex]);
    if (windowTarget && s==windowTarget) return windowFrame(s);
    if (frameLimiter && !vsyncOnly) {
        HRESULT hr=ss.Flip(s,alt,flags|DDFLIP_NOVSYNC);
        if (hr!=DDERR_INVALIDPARAMS && hr!=DDERR_UNSUPPORTED && hr!=DDERR_INVALIDCAPS) return hr;
        vsyncOnly=1;
    }
    return ss.Flip(s,alt,flags);
}
