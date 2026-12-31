/* Mod 025. The opening still advances one script step per frame while
   skipping. A full-size GDI readback and swap for every identical label
   can exhaust the skip timeout at high resolutions. Reuse only a known
   visible label, refreshing periodically in case the window was uncovered. */
enum { SKIP_REFRESH_MS=180 };
static enum { NORMAL_FRAME, NEW_SKIP_FRAME, KEEP_SKIP_FRAME } skipFrame;
static int skipVisible;
static DWORD skipShown;

static int reuseSkipFrame(int opening,DWORD now) {
    if (!opening || !skipVisible || now-skipShown>=SKIP_REFRESH_MS) return 0;
    skipFrame=KEEP_SKIP_FRAME;
    return 1;
}

static void presentedSkipFrame(int success) {
    skipVisible=success && skipFrame==NEW_SKIP_FRAME;
    /* A slow readback must not use up the refresh interval itself. */
    if (skipVisible) skipShown=GetTickCount();
}
