/* Run the actual limiter against a virtual 10 MHz clock. No wall-clock
   thresholds or graphics driver are needed on the build host. */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
typedef int64_t LONGLONG;
typedef uint32_t DWORD;
typedef struct { LONGLONG QuadPart; } LARGE_INTEGER;
typedef void *HANDLE;
typedef int HRESULT,Surf;
enum { FALSE=0, TIMER_MODIFY_STATE=2, SYNCHRONIZE=4, DDFLIP_NOVSYNC=8,
       DDERR_INVALIDPARAMS=-1, DDERR_UNSUPPORTED=-2, DDERR_INVALIDCAPS=-3,
       WAIT_FAILED=-1 };
static LONGLONG ticks=50000000;
static int waits,reject,flips;
static DWORD last;
#define QueryPerformanceFrequency(p) ((p)->QuadPart=10000000,1)
#define QueryPerformanceCounter(p) ((p)->QuadPart=ticks,1)
#define CreateWaitableTimerExW(a,b,c,d) NULL
#define CreateWaitableTimerW(a,b,c) ((HANDLE)&ticks)
#define SetWaitableTimer(a,b,c,d,e,f) (ticks-=(b)->QuadPart,waits++,1)
#define WaitForSingleObject(a,b) 0
#define Sleep(n) (ticks+=(n)*10000)
static HRESULT mockFlip(Surf *s,Surf *alt,DWORD flags) {
    assert(!s && !alt);
    flips++;last=flags;
    return reject && (flags&DDFLIP_NOVSYNC) ? DDERR_UNSUPPORTED : 0;
}
static struct { HRESULT (*Flip)(Surf*,Surf*,DWORD); } ss={mockFlip};
static Surf *windowTarget;
static int copies;
static HRESULT windowFrame(Surf *s) {
    assert(s && s==windowTarget);
    copies++;
    return 0;
}
#include "recursos/plus/frame_limit.h"
static DWORD clockMS;
#define GetTickCount() clockMS
#include "recursos/plus/skip_frame.h"

static void checkSkipFrames(void) {
    /* No label on startup, after a failed swap or after a loading frame. */
    assert(!reuseSkipFrame(1,10));
    skipFrame=NEW_SKIP_FRAME;
    clockMS=20;
    presentedSkipFrame(0);
    assert(!reuseSkipFrame(1,21));
    skipFrame=NEW_SKIP_FRAME;
    clockMS=30;
    presentedSkipFrame(1);
    assert(!reuseSkipFrame(0,31)); /* ordinary dialogue */
    skipFrame=NORMAL_FRAME;
    presentedSkipFrame(1);
    assert(!reuseSkipFrame(1,33));
    /* Repeated frames must not push the refresh deadline into the future,
       even across the 32-bit GetTickCount rollover. */
    DWORD start=UINT32_MAX-50;
    skipFrame=NEW_SKIP_FRAME;
    clockMS=start;
    presentedSkipFrame(1);
    for (DWORD i=1;i<SKIP_REFRESH_MS;i++) {
        skipFrame=NORMAL_FRAME;
        assert(reuseSkipFrame(1,start+i) && skipFrame==KEEP_SKIP_FRAME);
    }
    skipFrame=NORMAL_FRAME;
    assert(!reuseSkipFrame(1,start+SKIP_REFRESH_MS));
    assert(skipFrame==NORMAL_FRAME);
}

int main(void) {
    checkSkipFrames();
    const int rates[]={30,45,60,100,230,0};
    frameLimiter=1;
    for (int i=0;i<LIMIT_COUNT;i++) {
        assert(frameRates[i]==rates[i]);
        setFrameIndex(i);
        assert(!nextFrame);
        waits=0;
        LONGLONG start=ticks;
        assert(!flipFrame(NULL,NULL,1));
        assert(last==(1|DDFLIP_NOVSYNC) && ticks==start);
        for (int frame=1;frame<=600;frame++) {
            ticks+=10000+frame%17;
            assert(!flipFrame(NULL,NULL,1));
        }
        if (!rates[i]) {assert(!waits);continue;}
        double drift=ticks-start-600*10000000./rates[i];
        assert(waits==600 && drift>-302 && drift<302);
        ticks+=50000000;
        assert(!flipFrame(NULL,NULL,1) && waits==600); /* long load */
        assert(!flipFrame(NULL,NULL,1) && waits==601); /* resume normally */
    }
    setFrameIndex(-1);setFrameIndex(LIMIT_COUNT);
    assert(frameIndex==LIMIT_COUNT-1);
    reject=1;flips=0;
    assert(!flipFrame(NULL,NULL,1) && flips==2 && last==1);
    assert(!flipFrame(NULL,NULL,1) && flips==3 && last==1);
    frameLimiter=0;
    setFrameIndex(0);
    assert(!flipFrame(NULL,NULL,0) && !last && !nextFrame);
    Surf window=0;
    windowTarget=&window;
    flips=waits=0;
    assert(!flipFrame(&window,NULL,0) && copies==1 && !nextFrame);
    frameLimiter=1;
    assert(!flipFrame(&window,NULL,0) && copies==2);
    assert(!flipFrame(&window,NULL,0) && copies==3 && waits==1 && !flips);
    return 0;
}
