/*
 * Kon-Kon Kitsune - front-end do PS4 (sem SDL).
 * Video: VideoOut direto (ps4_video.c). Som: sceAudioOut. Controle: scePad.
 * Mesmo esquema do sample mic-test do ps4-kit.
 *
 * Controle: X = proximo estilo (ou acao no jogo)   L1/R1 = trocar estilo
 *           Quadrado = pausa   Triangulo = creditos   Options = minigame
 *           Circulo = sair do minigame / sair do app   L2 = trocar o idioma
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/types.h>
#include <orbis/Sysmodule.h>

#include "kitsune_core.h"
#include "ps4_video.h"

int sceUserServiceInitialize(void *params);
int sceUserServiceGetInitialUser(int *user);
int scePadInit(void);
int scePadOpen(int userId, int type, int index, void *param);
int scePadReadState(int handle, void *data);
int sceAudioOutInit(void);
int sceAudioOutOpen(int userId, int type, int index, unsigned len, unsigned freq, unsigned param);
int sceAudioOutOutput(int handle, const void *buf);
int sceSystemServiceLoadExec(const char *path, char *const argv[]);
unsigned long sceKernelGetProcessTime(void);                 /* microssegundos desde o inicio do app */
int sceSystemServiceParamGetInt(int paramId, int *value);   /* paramId 1 = idioma do console */

/* log de diagnostico: /data/kitsune-fly.log */
void klog_ext(const char *msg)
{
    int fd = open("/data/kitsune-fly.log", O_WRONLY | O_CREAT | O_APPEND, 0666);
    if (fd >= 0) { write(fd, msg, strlen(msg)); write(fd, "\n", 1); fsync(fd); close(fd); }
}

#define BTN_OPTIONS  0x0008u
#define BTN_UP       0x0010u
#define BTN_RIGHT    0x0020u
#define BTN_DOWN     0x0040u
#define BTN_LEFT     0x0080u
#define BTN_L2       0x0100u
#define BTN_L1       0x0400u
#define BTN_R1       0x0800u
#define BTN_TRIANGLE 0x1000u
#define BTN_CIRCLE   0x2000u
#define BTN_CROSS    0x4000u
#define BTN_SQUARE   0x8000u

#define GRAIN 512   /* quadros de audio por bloco (10,7 ms a 48 kHz) */

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static volatile int g_quit = 0;
static int g_user = 0;

static void *audio_thread(void *arg)
{
    (void)arg;
    sceAudioOutInit();
    char b[80];
    /* a porta "main" pede o usuario de sistema (0xFF); se falhar, tenta o usuario atual */
    int out = sceAudioOutOpen(0xff, 0 /* main */, 0, GRAIN, KF_AUDIO_RATE, 1 /* S16 estereo */);
    snprintf(b, sizeof b, "audio: sceAudioOutOpen(sistema)=0x%08x", (unsigned)out);
    klog_ext(b);
    if (out < 0) {
        out = sceAudioOutOpen(g_user, 0, 0, GRAIN, KF_AUDIO_RATE, 1);
        snprintf(b, sizeof b, "audio: sceAudioOutOpen(usuario)=0x%08x", (unsigned)out);
        klog_ext(b);
    }
    if (out < 0) return NULL;
    static int16_t buf[GRAIN * 2];
    while (!g_quit) {
        pthread_mutex_lock(&g_lock);
        kf_audio(buf, GRAIN);
        pthread_mutex_unlock(&g_lock);
        sceAudioOutOutput(out, buf);   /* bloqueia pelo tempo do bloco */
    }
    return NULL;
}

static float clamp1(float v) { return v > 1.f ? 1.f : (v < -1.f ? -1.f : v); }

/* relogio do jogo: o do proprio kernel do PS4 */
static double now_s(void)
{
    return (double)sceKernelGetProcessTime() * 1e-6;
}

/* so para o diagnostico: o relogio da libc, para comparar com o do kernel */
static double mono_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/* progresso salvo em /data (mesma pasta do log): recordes, segredos, partidas, estilos vistos */
#define SAVE_PATH "/data/kon-kon-kitsune.sav"
static int g_saved[12];

static void save_load(void)
{
    char buf[200];
    int fd = open(SAVE_PATH, O_RDONLY, 0);
    if (fd < 0) return;
    int n = (int)read(fd, buf, sizeof buf - 1);
    close(fd);
    if (n <= 0) return;
    buf[n] = 0;
    int v[12] = { 0 }, k = 0;
    for (const char *p = buf; *p && k < 12; ) {     /* ate 12 numeros separados por espaco (arquivos antigos tem 8) */
        while (*p == ' ' || *p == '\n') p++;
        if (*p < '0' || *p > '9') break;
        int x = 0;
        while (*p >= '0' && *p <= '9') { x = x * 10 + (*p - '0'); if (x > 100000000) x = 100000000; p++; }
        v[k++] = x;
    }
    if (k < 8) return;      /* o que faltar fica 0 */
    kf_set_bests(v);
    if (v[3] >= 0 && v[3] <= KF_LANG_KON) kf_set_language(v[3]);
    kf_set_extra(v + 4);
    memcpy(g_saved, v, sizeof g_saved);
    klog_ext("progresso carregado");
}

static void save_if_changed(void)
{
    int v[12];
    kf_get_bests(v);
    v[3] = kf_get_language();
    kf_get_extra(v + 4);
    if (!memcmp(v, g_saved, sizeof v)) return;
    char buf[200];
    int n = snprintf(buf, sizeof buf, "%d %d %d %d %d %d %d %d %d %d %d %d\n", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10], v[11]);
    int fd = open(SAVE_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (fd < 0) { klog_ext("nao consegui salvar progresso"); return; }
    write(fd, buf, (size_t)n);
    close(fd);
    memcpy(g_saved, v, sizeof g_saved);
}

int main(void)
{
    klog_ext("== Kon-Kon Kitsune: main start");

    int r1 = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE);
#ifdef ORBIS_SYSMODULE_INTERNAL_USER_SERVICE
    int r2 = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);
#else
    int r2 = 0;
#endif
#ifdef ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT
    int r3 = sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT);
#else
    int r3 = 0;
#endif
    {
        char b[96];
        snprintf(b, sizeof b, "modulos: system=0x%x user=0x%x video=0x%x", (unsigned)r1, (unsigned)r2, (unsigned)r3);
        klog_ext(b);
    }

#ifdef ORBIS_SYSMODULE_INTERNAL_AUDIOOUT
    klog_ext("carregando modulo AudioOut");
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_AUDIOOUT);
#endif
    int us = sceUserServiceInitialize(NULL);
    int ur = sceUserServiceGetInitialUser(&g_user);
    {
        char b[96];
        snprintf(b, sizeof b, "user: init=0x%x user=0x%x rc=0x%x", (unsigned)us, (unsigned)g_user, (unsigned)ur);
        klog_ext(b);
    }

    int vr = pv_init();
    if (vr != 0) {
        char b[48];
        snprintf(b, sizeof b, "pv_init falhou: %d", vr);
        klog_ext(b);
    } else {
        klog_ext("video ok");
    }

    scePadInit();
    int pad = scePadOpen(g_user, 0, 0, NULL);
    {
        char b[48];
        snprintf(b, sizeof b, "scePadOpen=0x%08x", (unsigned)pad);
        klog_ext(b);
    }

    kf_init();
    kf_set_input_kind(KF_INPUT_PS);
    {   /* idioma do console: 2 FR, 3 ES, 7 e 17 PT, 20 ES-LA, 22 FR-CA; o resto cai no inglês */
        int sl = -1, lang = KF_LANG_EN;
        if (sceSystemServiceParamGetInt(1, &sl) == 0) {
            if (sl == 7 || sl == 17) lang = KF_LANG_PT;
            else if (sl == 3 || sl == 20) lang = KF_LANG_ES;
            else if (sl == 2 || sl == 22) lang = KF_LANG_FR;
        }
        kf_set_language(lang);
        char lb[64];
        snprintf(lb, sizeof lb, "idioma do console: %d -> %d", sl, lang);
        klog_ext(lb);
    }
    save_load();
    {   time_t tt = time(NULL); struct tm *lt = localtime(&tt); kf_set_hour(lt ? lt->tm_hour : -1); }
    klog_ext("kf_init ok");

    pthread_t th;
    if (pthread_create(&th, NULL, audio_thread, NULL) == 0) pthread_detach(th);
    else klog_ext("audio: pthread_create falhou");

    static uint32_t fb[KF_W * KF_H];
    uint32_t last = 0;
    double prev = now_s();
    double t_upd = 0, t_rnd = 0;
    int nfr = 0, nlog = 0, save_tick = 0;
    int dfr = 0, dlog = 0, dclamp = 0;
    float dmax = 0.f;
    double d_t0 = now_s(), d_m0 = mono_s();
    klog_ext("loop start");

    while (!g_quit) {
        uint8_t data[128] __attribute__((aligned(16)));
        memset(data, 0, sizeof data);
        uint32_t buttons = 0;
        float ix = 0.f, iy = 0.f;
        if (pad >= 0 && scePadReadState(pad, data) == 0) {
            memcpy(&buttons, data, 4);
            float ax = ((float)data[4] - 128.f) / 127.f;   /* analogico esquerdo */
            float ay = ((float)data[5] - 128.f) / 127.f;
            if (ax > 0.25f || ax < -0.25f) ix += ax;
            if (ay > 0.25f || ay < -0.25f) iy += ay;
        }
        uint32_t pressed = buttons & ~last;
        last = buttons;

        /* L1 + R1 + Triangulo juntos: fundo Orbis (e nada mais acontece com esses tres botoes) */
        const uint32_t XMB_MASK = BTN_L1 | BTN_R1 | BTN_TRIANGLE;
        static int xmb_latch = 0;
        if ((buttons & XMB_MASK) == XMB_MASK) {
            if (!xmb_latch) { xmb_latch = 1; kf_toggle_xmb(); }
            pressed &= ~XMB_MASK;
        } else if (!(buttons & XMB_MASK)) xmb_latch = 0;
        if (xmb_latch) pressed &= ~XMB_MASK;
        if (pressed & BTN_UP) kf_secret(0);
        if (pressed & BTN_DOWN) kf_secret(1);
        if (pressed & BTN_LEFT) kf_secret(2);
        if (pressed & BTN_RIGHT) kf_secret(3);
        if (pressed & BTN_OPTIONS) kf_toggle_game();
        if (pressed & BTN_CROSS) { if (kf_in_game()) kf_game_action(); else kf_next_style(); }
        if (pressed & BTN_R1) { if (!kf_difficulty_step(1)) kf_next_style(); }
        if (pressed & BTN_L1) { if (!kf_difficulty_step(-1)) kf_prev_style(); }
        if (pressed & BTN_SQUARE) kf_toggle_pause();
        if (pressed & BTN_L2) kf_next_language();
        if ((pressed & BTN_TRIANGLE) && !kf_in_game()) kf_toggle_credits();
        if (pressed & BTN_CIRCLE) { if (kf_in_game()) kf_toggle_game(); else g_quit = 1; }
        if (!kf_in_game()) {
            if (pressed & BTN_RIGHT) kf_next_style();
            if (pressed & BTN_LEFT) kf_prev_style();
        }
        if (buttons & BTN_LEFT)  ix -= 1.f;
        if (buttons & BTN_RIGHT) ix += 1.f;
        if (buttons & BTN_UP)    iy -= 1.f;
        if (buttons & BTN_DOWN)  iy += 1.f;
        kf_set_input(clamp1(ix), clamp1(iy));

        double now = now_s();
        float dt = (float)(now - prev);
        prev = now;
        if (dt > 0.25f) dt = 0.25f;
        /* diagnostico: quadros por segundo reais e se os dois relogios andam na mesma velocidade */
        dfr++;
        if (dt > dmax) dmax = dt;
        if (dt >= 0.05f) dclamp++;
        if (dfr == 300) {
            double t1 = now_s(), m1 = mono_s();
            if (dlog < 4) {
                char b[160];
                snprintf(b, sizeof b, "fps=%.1f dt_max=%.1f ms quadros>=50ms=%d relogio_kernel/libc=%.3f",
                         300.0 / (t1 - d_t0), dmax * 1000.f, dclamp, (t1 - d_t0) / (m1 - d_m0));
                klog_ext(b);
                dlog++;
            }
            dfr = 0; dmax = 0.f; dclamp = 0; d_t0 = t1; d_m0 = m1;
        }

        double ta = now_s();
        pthread_mutex_lock(&g_lock);
        kf_update(dt);
        pthread_mutex_unlock(&g_lock);
        if ((++save_tick & 127) == 0) save_if_changed();
        double tb = now_s();
        kf_render(fb);
        double tc = now_s();
        t_upd += tb - ta; t_rnd += tc - tb;
        if (++nfr == 120) {
            if (nlog < 4) {
                char b[96];
                snprintf(b, sizeof b, "medias/quadro: update=%.2f ms render=%.2f ms", t_upd * 1000 / 120, t_rnd * 1000 / 120);
                klog_ext(b);
                nlog++;
            }
            nfr = 0; t_upd = t_rnd = 0;
        }
        if (vr == 0) pv_present(fb); else usleep(16000);
    }

    save_if_changed();
    klog_ext("saindo");
    pv_shutdown();
    sceSystemServiceLoadExec("exit", NULL);
    return 0;
}
