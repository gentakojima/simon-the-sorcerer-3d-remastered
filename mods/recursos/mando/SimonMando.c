/* Mod 004. Lanzador para el escritorio virtual de Wine. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <string.h>
#ifdef REMASTERED
#include "shortcuts.h"
static BOOL fairyEnabled;
#endif

/* El orden deja los modificadores antes de las teclas que modifican. */
enum tecla { CORRER, MIRAR, USAR, ARRIBA, ABAJO, IZQ, DER, ACCION, EXAMINAR,
             AGACHAR, OBJETO, LIBRO, SALIR, OMITIR, SI, NO,
#ifdef REMASTERED
             HADA,
#endif
             TOTAL };
#ifdef REMASTERED
static BYTE teclas[TOTAL] = {
#else
static const BYTE teclas[TOTAL] = {
#endif
    VK_LSHIFT, VK_TAB, VK_LMENU, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN,
    'X', 'Z', 'C', VK_SPACE, VK_ESCAPE, VK_BACK, 'Y', 'N'
#ifdef REMASTERED
    , VK_F8 /* A non-printing shortcut won't type G into a save name. */
#endif
};
#define BIT(n) (1u << (n))
#define BOTON(n) (p->wButtons & XINPUT_GAMEPAD_##n)

typedef struct {
    int lx, ly, rx, ry;
#ifdef REMASTERED
    BOOL confirmar,keyboardLook;
    PadShortcut shortcut;
#else
    BOOL atras, confirmar;
    DWORD ultimo, fin;
#endif
} Mando;

/* Histéresis para evitar repeticiones cerca de la zona muerta. */
static int eje(int x, int previo) {
    if (x >= 14500 || (previo == 1 && x > 9500)) return 1;
    if (x <= -14500 || (previo == -1 && x < -9500)) return -1;
    return 0;
}

static unsigned traducir(Mando *m, const XINPUT_GAMEPAD *p, DWORD ahora) {
    unsigned k = 0;
    m->lx = eje(p->sThumbLX, m->lx);
    m->ly = eje(p->sThumbLY, m->ly);
    m->rx = eje(p->sThumbRX, m->rx);
    m->ry = eje(p->sThumbRY, m->ry);

    /* El ReadMe del juego advierte de cuelgues al repetir Retroceso. */
#ifdef REMASTERED
    int fairy = fairyEnabled && p->bRightTrigger > 80 && p->bLeftTrigger <= 80 &&
                p->wButtons == XINPUT_GAMEPAD_BACK;
    int shortcut = padShortcut(&m->shortcut, !!BOTON(BACK), fairy, ahora);
    if (shortcut == PAD_FAIRY) return BIT(HADA);
    if (shortcut == PAD_HISTORY) k |= BIT(OMITIR);
#else
    if (BOTON(BACK) && !m->atras && (!m->ultimo || ahora - m->ultimo >= 500)) {
        m->ultimo = ahora;
        m->fin = ahora + 100;
    }
    m->atras = !!BOTON(BACK);
    if (m->ultimo && (LONG)(m->fin - ahora) > 0) k |= BIT(OMITIR);
#endif
    if (BOTON(START) && (BOTON(A) || BOTON(B))) {
        m->confirmar = TRUE;
        return BOTON(A) ? BIT(SI) : BIT(NO);
    }
    /* No repetir Esc ni usar un objeto al soltar una combinación. */
    if (m->confirmar && (BOTON(START) || BOTON(A) || BOTON(B))) return 0;
    m->confirmar = FALSE;
    if (BOTON(START)) return BIT(SALIR);
    /* Alt se envía solo para evitar Alt+Tab, Alt+Enter y Alt+Espacio. */
    if (BOTON(B)) return BIT(USAR);

#ifdef REMASTERED
    /* Only the deliberate Look action enters first person. Outside it
       the renderer reads the right stick without emitting any keys. */
    int mirar = p->bLeftTrigger > 80;
    int view = (mirar || m->keyboardLook) && (m->rx || m->ry);
    int x = view ? m->rx : m->lx;
    int y = view ? m->ry : m->ly;
#else
    int mirar = m->rx || m->ry || BOTON(RIGHT_THUMB) || p->bLeftTrigger > 80;
    int x = m->rx || m->ry ? m->rx : m->lx;
    int y = m->rx || m->ry ? m->ry : m->ly;
#endif
    if (BOTON(DPAD_LEFT) || BOTON(DPAD_RIGHT))
        x = !!BOTON(DPAD_RIGHT) - !!BOTON(DPAD_LEFT);
    if (BOTON(DPAD_UP) || BOTON(DPAD_DOWN))
        y = !!BOTON(DPAD_UP) - !!BOTON(DPAD_DOWN);
    if (mirar) k |= BIT(MIRAR);
    if (x > 0) k |= BIT(DER);
    if (x < 0) k |= BIT(IZQ);
    if (y > 0) k |= BIT(ARRIBA);
    if (y < 0) k |= BIT(ABAJO);
    if (BOTON(A)) k |= BIT(ACCION);
    if (BOTON(X)) k |= BIT(EXAMINAR);
    if (BOTON(Y)) k |= BIT(LIBRO);
#ifdef REMASTERED
    if (BOTON(RIGHT_THUMB)) k |= BIT(AGACHAR);
#else
    if (BOTON(LEFT_THUMB)) k |= BIT(AGACHAR);
#endif
    if (BOTON(LEFT_SHOULDER)) k |= BIT(CORRER) | BIT(OBJETO);
    if (BOTON(RIGHT_SHOULDER)) k |= BIT(OBJETO);
    else if (!mirar && p->bRightTrigger > 80) k |= BIT(CORRER);
    return k;
}

/* Transiciones por código de exploración, incluidas las flechas extendidas
   de DirectInput. Soltar antes de pulsar evita combinaciones transitorias. */
static unsigned enviar(unsigned previo, unsigned nuevo) {
    INPUT eventos[TOTAL] = {0};
    unsigned cantidad = 0;
    for (int paso = 0; paso < 2; paso++) {
        for (int j = 0; j < TOTAL; j++) {
            int i = paso ? j : TOTAL - j - 1;
            if (!((previo ^ nuevo) & BIT(i)) || !!(nuevo & BIT(i)) != paso)
                continue;
            KEYBDINPUT *key = &eventos[cantidad].ki;
            eventos[cantidad++].type = INPUT_KEYBOARD;
            key->wScan = (WORD)MapVirtualKeyW(teclas[i], MAPVK_VK_TO_VSC);
            key->dwFlags = KEYEVENTF_SCANCODE | (paso ? 0 : KEYEVENTF_KEYUP);
            if (i >= ARRIBA && i <= DER) key->dwFlags |= KEYEVENTF_EXTENDEDKEY;
        }
    }
    if (cantidad && SendInput(cantidad, eventos, sizeof(INPUT)) != cantidad)
        return previo;
    return nuevo;
}

static void jugar(PROCESS_INFORMATION *juego) {
    Mando mando = {0};
    XINPUT_STATE estado;
    DWORD pad = XUSER_MAX_COUNT, proxima = 0;
    unsigned teclasPulsadas = 0;
    BOOL esperarReposo = TRUE;
    for (;;) {
        DWORD pid = 0, ahora = GetTickCount();
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        BOOL activo = pid == juego->dwProcessId;
        if (activo && pad == XUSER_MAX_COUNT && (!proxima || (LONG)(ahora - proxima) >= 0)) {
            for (DWORD n = 0; n < XUSER_MAX_COUNT; ++n)
                if (XInputGetState(n, &estado) == ERROR_SUCCESS) { pad = n; break; }
            proxima = ahora + 500;
        }
        unsigned nuevo = 0;
        if (activo && pad < XUSER_MAX_COUNT && XInputGetState(pad, &estado) == ERROR_SUCCESS) {
#ifdef REMASTERED
            /* Ignore the Tab we just injected while LT was down. */
            mando.keyboardLook = !(teclasPulsadas & BIT(MIRAR)) && (GetAsyncKeyState(VK_TAB)&0x8000);
#endif
            nuevo = traducir(&mando, &estado.Gamepad, ahora);
            if (!nuevo) esperarReposo = FALSE;
            if (esperarReposo) nuevo = 0;
        } else {
            pad = XUSER_MAX_COUNT;
            esperarReposo = TRUE;
            memset(&mando, 0, sizeof mando);
        }
        if (teclasPulsadas != nuevo) teclasPulsadas = enviar(teclasPulsadas, nuevo);
        if (WaitForSingleObject(juego->hProcess, pad < XUSER_MAX_COUNT ? 8 : 80) != WAIT_TIMEOUT)
            break;
    }
    enviar(teclasPulsadas, 0);
}

int WINAPI WinMain(HINSTANCE instancia, HINSTANCE anterior, LPSTR argumentos, int mostrar) {
    (void)instancia; (void)anterior; (void)mostrar;
#ifdef REMASTERED
    /* View / Share opens dialogue history without sending Backspace. */
    WCHAR option[4];
    if (GetEnvironmentVariableW(L"SIMON_HISTORY",option,4)==1 && option[0]==L'1')
        teclas[OMITIR]='H';
    fairyEnabled = (GetEnvironmentVariableW(L"SIMON_FAIRY_GUIDE",option,4)==1 && option[0]==L'1') ||
                   (GetEnvironmentVariableW(L"SIMON_FAIRY_HINTS",option,4)==1 && option[0]==L'1');
#endif
    STARTUPINFOW inicio = {0};
    PROCESS_INFORMATION juego;
    inicio.cb = sizeof inicio;
    WCHAR comando[64] = L"Simon3D.exe";
    /* Con doble clic se admite también una instalación sin el mod 001. */
    if (!*argumentos || strstr(argumentos, "-snafu")) lstrcatW(comando, L" -snafu");
    if (!CreateProcessW(L".\\Simon3D.exe", comando, NULL, NULL, FALSE, 0, NULL, NULL, &inicio, &juego)) {
        MessageBoxW(NULL, L"No se pudo iniciar Simon3D.exe.", L"SimonMando", MB_ICONERROR);
        return 1;
    }
    CloseHandle(juego.hThread);
    jugar(&juego);
    DWORD resultado = 1;
    GetExitCodeProcess(juego.hProcess, &resultado);
    CloseHandle(juego.hProcess);
    return (int)resultado;
}
