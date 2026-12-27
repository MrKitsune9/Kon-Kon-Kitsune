/* Kon-Kon Kitsune para Nintendo Wii (devkitPPC + libogc), via Homebrew Channel.
 *
 * Vídeo: o quadro de 240x135 é convertido para YCbCr e escalado no framebuffer externo (XFB).
 * Áudio: o ASND toca o mesmo sintetizador dos outros sistemas (48 kHz, estéreo), com dois buffers.
 * Controles: Wiimote de lado (padrão), Wiimote + Nunchuk, Classic Controller ou controle de GameCube.
 * Progresso salvo no cartão SD em /apps/KonKonKitsune/save.txt.
 *
 * Por Mr.Kitsune9. Licença MIT.
 */
#include <gccore.h>
#include <ogc/conf.h>
#include <ogc/lwp_watchdog.h>
#include <wiiuse/wpad.h>
#include <asndlib.h>
#include <fat.h>
#include <sys/stat.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "kitsune_core.h"

#define AFRAMES 1536        /* 32 ms por buffer */

static void *g_xfb[2];
static int g_fb_idx;
static GXRModeObj *g_rmode;
static volatile int g_quit;
static int g_out_w, g_out_h, g_out_y0;
static int g_xmap[640];
static int g_ymap[576];
static u32 g_row[320] __attribute__((aligned(32)));

static s16 g_abuf[2][AFRAMES * 2] __attribute__((aligned(32)));
static int g_anext = 1;

static void on_reset(u32 irq, void *ctx) { (void)irq; (void)ctx; g_quit = 1; }
static void on_power(void) { g_quit = 1; }

/* ------------------------------------------------------------------ */
/* progresso salvo                                                      */
/* ------------------------------------------------------------------ */
#define SAVE_DIR "/apps/KonKonKitsune"
#define SAVE_PATH SAVE_DIR "/save.txt"
static int g_fat_ok;
static int g_saved[12];

static void save_load(void)
{
    if (!g_fat_ok) return;
    FILE *f = fopen(SAVE_PATH, "r");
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
    if (!g_fat_ok) return;
    int v[12];
    kf_get_bests(v);
    v[3] = kf_get_language();
    kf_get_extra(v + 4);
    if (!memcmp(v, g_saved, sizeof v)) return;
    mkdir(SAVE_DIR, 0777);
    FILE *f = fopen(SAVE_PATH, "w");
    if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d %d\n", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11]);
    fclose(f);
    memcpy(g_saved, v, sizeof g_saved);
}

/* ------------------------------------------------------------------ */
/* vídeo                                                                */
/* ------------------------------------------------------------------ */
static void video_init(void)
{
    VIDEO_Init();
    g_rmode = VIDEO_GetPreferredMode(NULL);
    g_xfb[0] = SYS_AllocateFramebuffer(g_rmode);
    g_xfb[1] = SYS_AllocateFramebuffer(g_rmode);
    VIDEO_Configure(g_rmode);
    const size_t words = (size_t)g_rmode->fbWidth * g_rmode->xfbHeight / 2;
    for (int i = 0; i < 2; i++) {
        u32 *p = (u32 *)g_xfb[i];
        for (size_t k = 0; k < words; k++) p[k] = 0x10801080;            /* preto em YCbCr */
        DCFlushRange(g_xfb[i], words * 4);
    }
    VIDEO_SetNextFramebuffer(g_xfb[0]);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (g_rmode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

    /* tela larga (16:9): a imagem 16:9 enche o quadro inteiro, que a TV estica; em 4:3 ficam faixas pretas */
    CONF_Init();
    const int wide = (CONF_GetAspectRatio() == CONF_ASPECT_16_9);
    g_out_w = g_rmode->fbWidth;
    if (g_out_w > 640) g_out_w = 640;
    g_out_h = wide ? (int)g_rmode->xfbHeight : g_out_w * 9 / 16;
    if (g_out_h > (int)g_rmode->xfbHeight) g_out_h = g_rmode->xfbHeight;
    if (g_out_h > 576) g_out_h = 576;
    g_out_y0 = ((int)g_rmode->xfbHeight - g_out_h) / 2;
    for (int x = 0; x < g_out_w; x++) g_xmap[x] = x * KF_W / g_out_w;
    for (int y = 0; y < g_out_h; y++) g_ymap[y] = y * KF_H / g_out_h;
}

static inline void rgb2yuv(u32 c, int *y, int *u, int *v)
{
    const int r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
    *y = ((66 * r + 129 * g + 25 * b + 128) >> 8) + 16;
    *u = ((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128;
    *v = ((112 * r - 94 * g - 18 * b + 128) >> 8) + 128;
}

static void video_present(const uint32_t *src)
{
    g_fb_idx ^= 1;
    u32 *dst = (u32 *)g_xfb[g_fb_idx];
    const int stride = g_rmode->fbWidth / 2;          /* palavras de 2 pixels por linha */
    int last_sy = -1;
    for (int y = 0; y < g_out_h; y++) {
        const int sy = g_ymap[y];
        u32 *line = dst + (size_t)(g_out_y0 + y) * stride;
        if (sy == last_sy) { memcpy(line, line - stride, (size_t)(g_out_w / 2) * 4); continue; }
        last_sy = sy;
        const uint32_t *row = src + sy * KF_W;
        for (int x = 0; x < g_out_w; x += 2) {
            int y0, u0, v0, y1, u1, v1;
            rgb2yuv(row[g_xmap[x]], &y0, &u0, &v0);
            rgb2yuv(row[g_xmap[x + 1]], &y1, &u1, &v1);
            line[x / 2] = ((u32)y0 << 24) | ((u32)((u0 + u1) >> 1) << 16) | ((u32)y1 << 8) | (u32)((v0 + v1) >> 1);
        }
    }
    DCFlushRange(dst, (size_t)stride * g_rmode->xfbHeight * 4);
    VIDEO_SetNextFramebuffer(g_xfb[g_fb_idx]);
    VIDEO_Flush();
    VIDEO_WaitVSync();
}

/* ------------------------------------------------------------------ */
/* áudio                                                                */
/* ------------------------------------------------------------------ */
static void audio_init(void)
{
    ASND_Init();
    ASND_Pause(0);
    kf_audio(g_abuf[0], AFRAMES);
    DCFlushRange(g_abuf[0], sizeof g_abuf[0]);
    ASND_SetVoice(0, VOICE_STEREO_16BIT, KF_AUDIO_RATE, 0, g_abuf[0], sizeof g_abuf[0], 255, 255, NULL);
}

static void audio_pump(void)
{
    if (ASND_StatusVoice(0) != SND_WAITING) return;
    kf_audio(g_abuf[g_anext], AFRAMES);
    DCFlushRange(g_abuf[g_anext], sizeof g_abuf[g_anext]);
    if (ASND_AddVoice(0, g_abuf[g_anext], sizeof g_abuf[g_anext]) == SND_OK) g_anext ^= 1;
}

/* ------------------------------------------------------------------ */
/* controles: tudo vira o mesmo conjunto de botões                      */
/* ------------------------------------------------------------------ */
enum {
    B_UP = 1 << 0, B_DOWN = 1 << 1, B_LEFT = 1 << 2, B_RIGHT = 1 << 3,
    B_ACT = 1 << 4, B_BACK = 1 << 5, B_PAUSE = 1 << 6, B_CRED = 1 << 7,
    B_LANG = 1 << 8, B_GAME = 1 << 9, B_L = 1 << 10, B_R = 1 << 11, B_QUIT = 1 << 12,
    B_SIDE_L = 1 << 13, B_SIDE_R = 1 << 14      /* Wiimote de lado: esquerda/direita fisicas trocam de estilo */
};

static unsigned read_buttons(float *ix, float *iy)
{
    unsigned b = 0;
    PAD_ScanPads();
    WPAD_ScanPads();

    const u16 ph = PAD_ButtonsHeld(0);
    if (ph) {
        if (ph & PAD_BUTTON_UP) b |= B_UP;
        if (ph & PAD_BUTTON_DOWN) b |= B_DOWN;
        if (ph & PAD_BUTTON_LEFT) b |= B_LEFT;
        if (ph & PAD_BUTTON_RIGHT) b |= B_RIGHT;
        if (ph & PAD_BUTTON_A) b |= B_ACT;
        if (ph & PAD_BUTTON_B) b |= B_BACK;
        if (ph & PAD_BUTTON_X) b |= B_PAUSE;
        if (ph & PAD_BUTTON_Y) b |= B_CRED;
        if (ph & PAD_TRIGGER_Z) b |= B_LANG;
        if (ph & PAD_BUTTON_START) b |= B_GAME;
        if (ph & PAD_TRIGGER_L) b |= B_L;
        if (ph & PAD_TRIGGER_R) b |= B_R;
    }
    const float sx = PAD_StickX(0) / 72.f, sy = PAD_StickY(0) / 72.f;
    if (sx > 0.3f || sx < -0.3f) *ix += sx;
    if (sy > 0.3f || sy < -0.3f) *iy -= sy;

    const u32 wh = WPAD_ButtonsHeld(0);
    WPADData *wd = WPAD_Data(0);
    const u32 ext = wd ? wd->exp.type : 0;
    if (ext == WPAD_EXP_CLASSIC) {
        if (wh & WPAD_CLASSIC_BUTTON_UP) b |= B_UP;
        if (wh & WPAD_CLASSIC_BUTTON_DOWN) b |= B_DOWN;
        if (wh & WPAD_CLASSIC_BUTTON_LEFT) b |= B_LEFT;
        if (wh & WPAD_CLASSIC_BUTTON_RIGHT) b |= B_RIGHT;
        if (wh & WPAD_CLASSIC_BUTTON_A) b |= B_ACT;
        if (wh & WPAD_CLASSIC_BUTTON_B) b |= B_BACK;
        if (wh & WPAD_CLASSIC_BUTTON_X) b |= B_PAUSE;
        if (wh & WPAD_CLASSIC_BUTTON_Y) b |= B_CRED;
        if (wh & WPAD_CLASSIC_BUTTON_MINUS) b |= B_LANG;
        if (wh & WPAD_CLASSIC_BUTTON_PLUS) b |= B_GAME;
        if (wh & (WPAD_CLASSIC_BUTTON_FULL_L | WPAD_CLASSIC_BUTTON_ZL)) b |= B_L;
        if (wh & (WPAD_CLASSIC_BUTTON_FULL_R | WPAD_CLASSIC_BUTTON_ZR)) b |= B_R;
        if (wh & WPAD_CLASSIC_BUTTON_HOME) b |= B_QUIT;
        if (wd->exp.classic.ljs.mag > 0.3f) {
            const float a = wd->exp.classic.ljs.ang * 3.14159265f / 180.f;
            *ix += wd->exp.classic.ljs.mag * sinf(a);
            *iy -= wd->exp.classic.ljs.mag * cosf(a);
        }
    } else if (ext == WPAD_EXP_NUNCHUK) {
        /* Wiimote em pé + Nunchuk: analógico move, A age */
        if (wh & WPAD_BUTTON_UP) b |= B_UP;
        if (wh & WPAD_BUTTON_DOWN) b |= B_DOWN;
        if (wh & WPAD_BUTTON_LEFT) b |= B_LEFT;
        if (wh & WPAD_BUTTON_RIGHT) b |= B_RIGHT;
        if (wh & WPAD_BUTTON_A) b |= B_ACT;
        if (wh & WPAD_BUTTON_B) b |= B_BACK;
        if (wh & WPAD_BUTTON_1) b |= B_PAUSE;
        if (wh & WPAD_BUTTON_2) b |= B_CRED;
        if (wh & WPAD_BUTTON_MINUS) b |= B_LANG;
        if (wh & WPAD_BUTTON_PLUS) b |= B_GAME;
        if (wh & WPAD_NUNCHUK_BUTTON_Z) b |= B_L;
        if (wh & WPAD_NUNCHUK_BUTTON_C) b |= B_R;
        if (wh & WPAD_BUTTON_HOME) b |= B_QUIT;
        if (wd->exp.nunchuk.js.mag > 0.3f) {
            const float a = wd->exp.nunchuk.js.ang * 3.14159265f / 180.f;
            *ix += wd->exp.nunchuk.js.mag * sinf(a);
            *iy -= wd->exp.nunchuk.js.mag * cosf(a);
        }
    } else if (wh) {
        /* Wiimote de lado (cruzeta à esquerda): "cima" da cruzeta aponta para a esquerda da tela */
        if (wh & WPAD_BUTTON_UP) b |= B_LEFT | B_SIDE_L;
        if (wh & WPAD_BUTTON_DOWN) b |= B_RIGHT | B_SIDE_R;
        if (wh & WPAD_BUTTON_LEFT) b |= B_DOWN;
        if (wh & WPAD_BUTTON_RIGHT) b |= B_UP;
        if (wh & WPAD_BUTTON_2) b |= B_ACT;
        if (wh & WPAD_BUTTON_1) b |= B_PAUSE;
        if (wh & WPAD_BUTTON_A) b |= B_BACK;
        if (wh & WPAD_BUTTON_B) b |= B_CRED;
        if (wh & WPAD_BUTTON_MINUS) b |= B_LANG;
        if (wh & WPAD_BUTTON_PLUS) b |= B_GAME;
        if (wh & WPAD_BUTTON_HOME) b |= B_QUIT;
    }
    return b;
}

static int system_language(void)
{
    switch (CONF_GetLanguage()) {
    case CONF_LANG_FRENCH: return KF_LANG_FR;
    case CONF_LANG_SPANISH: return KF_LANG_ES;
    default: return KF_LANG_EN;
    }
}

int main(void)
{
    video_init();
    PAD_Init();
    WPAD_Init();
    SYS_SetResetCallback(on_reset);
    SYS_SetPowerCallback(on_power);
    g_fat_ok = fatInitDefault();

    kf_init();
    kf_set_input_kind(KF_INPUT_NINTENDO);
    kf_set_language(system_language());
    save_load();
    {   time_t tt = time(NULL); struct tm *lt = localtime(&tt); kf_set_hour(lt ? lt->tm_hour : -1); }
    audio_init();

    static uint32_t fb[KF_W * KF_H];
    unsigned last = 0;
    u64 prev = gettime();
    int save_tick = 0, xmb_latch = 0;

    while (!g_quit) {
        float ix = 0.f, iy = 0.f;
        const unsigned b = read_buttons(&ix, &iy);
        const unsigned pressed = b & ~last;
        last = b;
        if (b & B_QUIT) break;

        const unsigned XMB = B_L | B_R | B_CRED;
        if ((b & XMB) == XMB) { if (!xmb_latch) { xmb_latch = 1; kf_toggle_xmb(); } }
        else if (!(b & XMB)) xmb_latch = 0;
        const unsigned p = xmb_latch ? (pressed & ~XMB) : pressed;

        if (p & B_UP) kf_secret(0);
        if (p & B_DOWN) kf_secret(1);
        if (p & B_LEFT) kf_secret(2);
        if (p & B_RIGHT) kf_secret(3);
        if (p & B_GAME) kf_toggle_game();
        if (p & B_ACT) { if (kf_in_game()) kf_game_action(); else kf_next_style(); }
        if (p & B_R) { if (!kf_difficulty_step(1)) kf_next_style(); }
        if (p & B_L) { if (!kf_difficulty_step(-1)) kf_prev_style(); }
        if (p & B_PAUSE) kf_toggle_pause();
        if (p & B_LANG) kf_next_language();
        if ((p & B_CRED) && !kf_in_game()) kf_toggle_credits();
        if (p & B_BACK) { if (kf_in_game()) kf_toggle_game(); }
        if (!kf_in_game()) {
            if (p & B_RIGHT) kf_next_style();
            if (p & B_LEFT) kf_prev_style();
        }
        if (b & B_LEFT) ix -= 1.f;
        if (b & B_RIGHT) ix += 1.f;
        if (b & B_UP) iy -= 1.f;
        if (b & B_DOWN) iy += 1.f;
        kf_set_input(ix > 1.f ? 1.f : (ix < -1.f ? -1.f : ix), iy > 1.f ? 1.f : (iy < -1.f ? -1.f : iy));

        const u64 now = gettime();
        float dt = (float)ticks_to_microsecs(now - prev) / 1000000.f;
        prev = now;
        if (dt > 0.25f) dt = 0.25f;
        kf_update(dt);
        kf_render(fb);
        audio_pump();
        video_present(fb);
        audio_pump();
        if ((++save_tick & 255) == 0) save_if_changed();
    }

    save_if_changed();
    ASND_End();
    exit(0);                  /* volta para o Homebrew Channel */
    return 0;
}
