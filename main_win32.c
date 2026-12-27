/* Kon-Kon Kitsune - versão "Windows clássico" (XP, Vista, 7, 8, 10, 11)
 *
 * Front-end Win32 puro, sem SDL: janela + GDI para o vídeo, waveOut para o áudio e winmm para o controle.
 * Só usa APIs que já existiam no Windows XP, por isso roda desde o XP SP2 (32 bits) até o Windows 11.
 * Por Mr.Kitsune9. Licença MIT.
 */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#ifndef WINVER
#define WINVER 0x0501
#endif
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "kitsune_core.h"

#define NBUF 6
#define BUF_FRAMES 1024

static HWND g_hwnd;
static HDC g_memdc;
static HBITMAP g_dib;
static uint32_t *g_pix;
static int g_quit;
static int g_kind = KF_INPUT_KEYS;
static CRITICAL_SECTION g_lock;
static WINDOWPLACEMENT g_wp;
static int g_full;

/* ------------------------------------------------------------------ */
/* áudio (waveOut, thread própria)                                     */
/* ------------------------------------------------------------------ */
static HWAVEOUT g_wo;
static WAVEHDR g_hdr[NBUF];
static int16_t g_abuf[NBUF][BUF_FRAMES * 2];
static HANDLE g_aev, g_athread;
static volatile int g_aquit;

static DWORD WINAPI audio_thread(LPVOID p)
{
    (void)p;
    while (!g_aquit) {
        WaitForSingleObject(g_aev, 40);
        for (int i = 0; i < NBUF; i++) {
            if (!(g_hdr[i].dwFlags & WHDR_DONE)) continue;
            EnterCriticalSection(&g_lock);
            kf_audio(g_abuf[i], BUF_FRAMES);
            LeaveCriticalSection(&g_lock);
            waveOutWrite(g_wo, &g_hdr[i], sizeof g_hdr[i]);
        }
    }
    return 0;
}

static void audio_start(void)
{
    WAVEFORMATEX wf;
    memset(&wf, 0, sizeof wf);
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = KF_AUDIO_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = wf.nSamplesPerSec * 4;
    g_aev = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&g_wo, WAVE_MAPPER, &wf, (DWORD_PTR)g_aev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { g_wo = NULL; return; }
    for (int i = 0; i < NBUF; i++) {
        memset(&g_hdr[i], 0, sizeof g_hdr[i]);
        g_hdr[i].lpData = (LPSTR)g_abuf[i];
        g_hdr[i].dwBufferLength = sizeof g_abuf[i];
        waveOutPrepareHeader(g_wo, &g_hdr[i], sizeof g_hdr[i]);
        g_hdr[i].dwFlags |= WHDR_DONE;           /* a thread preenche e manda tocar */
    }
    g_athread = CreateThread(NULL, 0, audio_thread, NULL, 0, NULL);
    SetEvent(g_aev);
}

static void audio_stop(void)
{
    g_aquit = 1;
    if (g_athread) { SetEvent(g_aev); WaitForSingleObject(g_athread, 1000); CloseHandle(g_athread); }
    if (g_wo) { waveOutReset(g_wo); for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(g_wo, &g_hdr[i], sizeof g_hdr[i]); waveOutClose(g_wo); }
}

/* ------------------------------------------------------------------ */
/* progresso salvo: %APPDATA%\KonKonKitsune\best.txt (mesmo formato do SDL)   */
/* ------------------------------------------------------------------ */
static char g_savepath[MAX_PATH];
static int g_saved[12];

static void save_init(void)
{
    const char *ad = getenv("APPDATA");
    if (!ad || !*ad) { snprintf(g_savepath, sizeof g_savepath, "best.txt"); return; }
    char dir[MAX_PATH];
    snprintf(dir, sizeof dir, "%s\\KonKonKitsune", ad);
    CreateDirectoryA(dir, NULL);
    snprintf(g_savepath, sizeof g_savepath, "%s\\best.txt", dir);
}

static void save_load(void)
{
    FILE *f = fopen(g_savepath, "r");
    if (!f) return;
    int v[12] = { 0 };
    int n = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11]);
    fclose(f);
    if (n < 3) return;
    kf_set_bests(v);
    if (n >= 4 && v[3] >= 0 && v[3] <= KF_LANG_KON) kf_set_language(v[3]);
    if (n >= 8) kf_set_extra(v + 4);
    memcpy(g_saved, v, sizeof g_saved);
}

static void save_if_changed(void)
{
    int v[12];
    kf_get_bests(v);
    v[3] = kf_get_language();
    kf_get_extra(v + 4);
    if (!memcmp(v, g_saved, sizeof v)) return;
    FILE *f = fopen(g_savepath, "w");
    if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d %d\n", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11]);
    fclose(f);
    memcpy(g_saved, v, sizeof g_saved);
}

/* ------------------------------------------------------------------ */
/* janela e vídeo                                                       */
/* ------------------------------------------------------------------ */
static void toggle_fullscreen(void)
{
    DWORD st = GetWindowLong(g_hwnd, GWL_STYLE);
    if (!g_full) {
        GetWindowPlacement(g_hwnd, &g_wp);
        SetWindowLong(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(g_hwnd, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        g_full = 1;
    } else {
        SetWindowLong(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(g_hwnd, &g_wp);
        SetWindowPos(g_hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        g_full = 0;
    }
}

static void present(HDC dc)
{
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    int cw = rc.right, ch = rc.bottom;
    if (cw <= 0 || ch <= 0) return;
    int w = cw, h = cw * KF_H / KF_W;                    /* mantém 16:9 e centraliza */
    if (h > ch) { h = ch; w = ch * KF_W / KF_H; }
    int x = (cw - w) / 2, y = (ch - h) / 2;
    if (x > 0) { RECT l = { 0, 0, x, ch }, r = { x + w, 0, cw, ch }; FillRect(dc, &l, (HBRUSH)GetStockObject(BLACK_BRUSH)); FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); }
    if (y > 0) { RECT t = { 0, 0, cw, y }, b = { 0, y + h, cw, ch }; FillRect(dc, &t, (HBRUSH)GetStockObject(BLACK_BRUSH)); FillRect(dc, &b, (HBRUSH)GetStockObject(BLACK_BRUSH)); }
    SetStretchBltMode(dc, COLORONCOLOR);                 /* pixel art: sem suavizar */
    StretchBlt(dc, x, y, w, h, g_memdc, 0, 0, KF_W, KF_H, SRCCOPY);
}

static void key_down(WPARAM vk, LPARAM lp)
{
    const int rep = (lp >> 30) & 1;
    if (vk == VK_UP || vk == 'W') { if (!rep) kf_secret(0); }
    else if (vk == VK_DOWN || vk == 'S') { if (!rep) kf_secret(1); }
    if (vk == VK_F11 || (vk == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { if (!rep) toggle_fullscreen(); return; }
    if (rep) return;
    g_kind = KF_INPUT_KEYS;
    kf_set_input_kind(g_kind);
    switch (vk) {
    case 'Z': case VK_SPACE: if (kf_in_game()) kf_game_action(); else kf_next_style(); break;
    case VK_RETURN: case 'G': kf_toggle_game(); break;
    case VK_RIGHT: case 'D': kf_secret(3); if (!kf_in_game()) kf_next_style(); break;
    case VK_LEFT: case 'A': kf_secret(2); if (!kf_in_game()) kf_prev_style(); break;
    case 'E': if (!kf_difficulty_step(1)) kf_next_style(); break;
    case 'Q': if (!kf_difficulty_step(-1)) kf_prev_style(); break;
    case 'C': kf_toggle_pause(); break;
    case 'V': if (!kf_in_game()) kf_toggle_credits(); break;
    case 'L': kf_next_language(); break;
    case 'X': kf_toggle_xmb(); break;
    case 'T': kf_toggle_storm(); break;
    case VK_ESCAPE: if (kf_in_game()) kf_toggle_game(); else g_quit = 1; break;
    default: break;
    }
}

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_CLOSE: g_quit = 1; return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        present(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_KEYDOWN: key_down(w, l); return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN || w == VK_F10) { key_down(w, l); return 0; } break;
    case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU) return 0; break;   /* Alt sozinho não abre o menu */
    case WM_KILLFOCUS: if (!kf_is_paused() && kf_in_game()) kf_toggle_pause(); break;
    default: break;
    }
    return DefWindowProc(h, m, w, l);
}

static int key_held(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

/* controle genérico/Xbox via winmm (existe desde o Win95) */
static void poll_pad(float *ix, float *iy)
{
    static DWORD last = 0;
    static int have = 0;
    JOYINFOEX ji;
    memset(&ji, 0, sizeof ji);
    ji.dwSize = sizeof ji;
    ji.dwFlags = JOY_RETURNALL | JOY_RETURNPOVCTS;
    if (joyGetPosEx(JOYSTICKID1, &ji) != JOYERR_NOERROR) { have = 0; return; }
    DWORD b = ji.dwButtons, pressed = have ? (b & ~last) : 0;
    have = 1;
    last = b;
    if (b) { g_kind = KF_INPUT_XBOX; kf_set_input_kind(g_kind); }
    float ax = ((float)ji.dwXpos - 32767.5f) / 32767.5f, ay = ((float)ji.dwYpos - 32767.5f) / 32767.5f;
    if (ax > 0.3f || ax < -0.3f) *ix += ax;
    if (ay > 0.3f || ay < -0.3f) *iy += ay;
    int up = 0, down = 0, left = 0, right = 0;
    if (ji.dwPOV != JOY_POVCENTERED && ji.dwPOV <= 36000) {
        DWORD a = ji.dwPOV;
        up = (a >= 31500 || a <= 4500); right = (a >= 4500 && a <= 13500);
        down = (a >= 13500 && a <= 22500); left = (a >= 22500 && a <= 31500);
    }
    static int pup, pdown, pleft, pright;
    if (up && !pup) kf_secret(0);
    if (down && !pdown) kf_secret(1);
    if (left && !pleft) { kf_secret(2); if (!kf_in_game()) kf_prev_style(); }
    if (right && !pright) { kf_secret(3); if (!kf_in_game()) kf_next_style(); }
    pup = up; pdown = down; pleft = left; pright = right;
    if (up) *iy -= 1.f;
    if (down) *iy += 1.f;
    if (left) *ix -= 1.f;
    if (right) *ix += 1.f;
    /* botões no padrão Xbox: 0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 Back, 7 Start */
    if (pressed & 1u) { if (kf_in_game()) kf_game_action(); else kf_next_style(); }
    if (pressed & 2u) { if (kf_in_game()) kf_toggle_game(); else kf_toggle_pause(); }
    if (pressed & 4u) { if (!kf_in_game()) kf_toggle_credits(); }
    if (pressed & 8u) kf_next_language();
    if (pressed & 16u) { if (!kf_difficulty_step(-1)) kf_prev_style(); }
    if (pressed & 32u) { if (!kf_difficulty_step(1)) kf_next_style(); }
    if (pressed & 64u) kf_next_language();
    if (pressed & 128u) kf_toggle_game();
}

static int system_language(void)
{
    switch (PRIMARYLANGID(GetUserDefaultLangID())) {
    case LANG_PORTUGUESE: return KF_LANG_PT;
    case LANG_SPANISH: return KF_LANG_ES;
    case LANG_FRENCH: return KF_LANG_FR;
    default: return KF_LANG_EN;
    }
}

static double now_s(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show)
{
    (void)hp; (void)cmd;
    g_wp.length = sizeof g_wp;
    InitializeCriticalSection(&g_lock);
    timeBeginPeriod(1);

    WNDCLASSA wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = wndproc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(hi, MAKEINTRESOURCE(1));
    wc.lpszClassName = "KonKonKitsune";
    if (!RegisterClassA(&wc)) return 1;
    RECT r = { 0, 0, 960, 540 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("KonKonKitsune", "Kon-Kon Kitsune", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, hi, NULL);
    if (!g_hwnd) return 1;

    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = KF_W;
    bi.bmiHeader.biHeight = -KF_H;                       /* de cima para baixo */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC wdc = GetDC(g_hwnd);
    g_memdc = CreateCompatibleDC(wdc);
    g_dib = CreateDIBSection(wdc, &bi, DIB_RGB_COLORS, (void **)&g_pix, NULL, 0);
    ReleaseDC(g_hwnd, wdc);
    if (!g_dib || !g_pix) return 1;
    SelectObject(g_memdc, g_dib);

    kf_init();
    kf_set_input_kind(KF_INPUT_KEYS);
    kf_set_language(system_language());
    save_init();
    save_load();
    {   time_t tt = time(NULL); struct tm *lt = localtime(&tt); kf_set_hour(lt ? lt->tm_hour : -1); }
    audio_start();
    (void)show;

    double prev = now_s();
    int save_tick = 0;
    while (!g_quit) {
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) g_quit = 1;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (g_quit) break;

        float ix = 0.f, iy = 0.f;
        if (GetForegroundWindow() == g_hwnd) {
            if (key_held(VK_LEFT) || key_held('A')) ix -= 1.f;
            if (key_held(VK_RIGHT) || key_held('D')) ix += 1.f;
            if (key_held(VK_UP) || key_held('W')) iy -= 1.f;
            if (key_held(VK_DOWN) || key_held('S')) iy += 1.f;
            poll_pad(&ix, &iy);
        }
        ix = ix > 1.f ? 1.f : (ix < -1.f ? -1.f : ix);
        iy = iy > 1.f ? 1.f : (iy < -1.f ? -1.f : iy);
        kf_set_input(ix, iy);

        double now = now_s();
        float dt = (float)(now - prev);
        prev = now;
        if (dt > 0.25f) dt = 0.25f;
        EnterCriticalSection(&g_lock);
        kf_update(dt);
        LeaveCriticalSection(&g_lock);
        kf_render((uint32_t *)g_pix);
        HDC dc = GetDC(g_hwnd);
        present(dc);
        ReleaseDC(g_hwnd, dc);
        if ((++save_tick & 127) == 0) save_if_changed();

        double spent = now_s() - now;                    /* trava em ~60 quadros por segundo */
        if (spent < 0.0165) Sleep((DWORD)((0.0165 - spent) * 1000.0));
    }

    save_if_changed();
    audio_stop();
    timeEndPeriod(1);
    return 0;
}
