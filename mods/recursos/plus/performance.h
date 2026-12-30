/* Optional measurements for ./Play.sh --benchmark. Record only the
   device class and frame interval, never key codes or gameplay data. */
static void recordPresentation(int loading,HRESULT hr) {
    static int checked,previous;
    static HANDLE stream=INVALID_HANDLE_VALUE;
    static LARGE_INTEGER frequency,last;
    if (!checked) {
        checked=1;
        char dir[64],name[96];
        DWORD n=GetEnvironmentVariableA("SIMON_BENCH_DIR",dir,sizeof dir);
        if (!n || n>=sizeof dir || strncmp(dir,".s3d-bench-",11) ||
            strspn(dir+11,"abcdefghijklmnopqrstuvwxyz0123456789_")!=n-11 ||
            !QueryPerformanceFrequency(&frequency)) return;
        snprintf(name,sizeof name,"%.63s\\frames.bin",dir);
        stream=CreateFileA(name,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_NEW,
                           FILE_ATTRIBUTE_TEMPORARY,NULL);
    }
    if (stream==INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    DWORD pid=0,mode=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    if (pid==GetCurrentProcessId() && SUCCEEDED(hr) && juego && back &&
        !loading && !abierto && !CAMPO(BYTE,0x6c8) && !benchmarkPaused) {
        if (menu) {
            if (CAMPO(BYTE,0x6ed) && !CAMPO(BYTE,0x719) && !CAMPO(BYTE,0x6bd)) mode=1;
        } else if (!skip.fast && !panel) {
            if (choosing || CAMPO(BYTE,0x634)) mode=8;
            else if (speechVisible || CAMPO(BYTE,0x6bc)) mode=9;
            else if (mundo) mode=(ayuda?2:5)+(dispositivo==TECLADO?0:dispositivo==RATON?1:2);
        }
    }
    benchmarkPaused=0;
    if (mode) {
        LONGLONG delta=previous==(int)mode?now.QuadPart-last.QuadPart:0;
        DWORD sample[2]={mode,(DWORD)((delta*1000000+frequency.QuadPart/2)/frequency.QuadPart)};
        DWORD wrote;
        if (!WriteFile(stream,sample,sizeof sample,&wrote,NULL) || wrote!=sizeof sample) {
            CloseHandle(stream);
            stream=INVALID_HANDLE_VALUE;
        }
    }
    last=now;
    previous=mode;
}
