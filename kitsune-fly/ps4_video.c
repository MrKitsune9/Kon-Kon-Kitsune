/* Video do PS4 direto pelo VideoOut (sem Piglet/GL), como no sample mic-test do ps4-kit.
   O nucleo gera um quadro ARGB 240x135; aqui ele e' ampliado 8x (vizinho mais proximo)
   para 1920x1080 e escrito num buffer de memoria de video. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <time.h>
#include <emmintrin.h>
#include "kitsune_core.h"
#include "ps4_video.h"

#define SCR_W 1920
#define SCR_H 1080
#define SCALE 8   /* 240*8 = 1920, 135*8 = 1080 */

int sceVideoOutOpen(int userId, int type, int index, const void *param);
void sceVideoOutSetBufferAttribute(void *attr, uint32_t format, uint32_t tiling, uint32_t aspect, uint32_t w, uint32_t h, uint32_t pitch);
int sceVideoOutRegisterBuffers(int handle, int start, void *const *addrs, int count, const void *attr);
int sceVideoOutSubmitFlip(int handle, int index, unsigned mode, int64_t arg);
int sceVideoOutGetFlipStatus(int handle, void *status);
int sceVideoOutClose(int handle);
int sceSystemServiceHideSplashScreen(void);
int sceKernelAllocateDirectMemory(off_t start, off_t end, size_t len, size_t align, int type, off_t *phys);
int sceKernelMapDirectMemory(void **addr, size_t len, int prot, int flags, off_t phys, size_t align);
size_t sceKernelGetDirectMemorySize(void);

void klog_ext(const char *m); /* definido em main_sdl.c */

static int g_video = -1;
static uint32_t *g_buf[2];
static int g_cur = 0;
static int64_t g_flips = 0;

int pv_init(void)
{
    const size_t SIZE = 8ull << 20;   /* 1920*1080*4 = 8.29 MB cabe em 8 MiB */
    off_t phys = 0;
    void *base = NULL;
    char b[96];

    g_video = sceVideoOutOpen(0xff, 0, 0, NULL);
    snprintf(b, sizeof b, "pv: sceVideoOutOpen=%d", g_video);
    klog_ext(b);
    if (g_video < 0) return 1;

    int r1 = sceKernelAllocateDirectMemory(0, (off_t)sceKernelGetDirectMemorySize(), 2 * SIZE, 2 << 20, 3 /* WC */, &phys);
    int r2 = r1 ? -1 : sceKernelMapDirectMemory(&base, 2 * SIZE, 0x33, 0, phys, 2 << 20);
    snprintf(b, sizeof b, "pv: direct mem alloc=%d map=%d", r1, r2);
    klog_ext(b);
    if (r1 != 0 || r2 != 0) return 2;

    g_buf[0] = (uint32_t *)base;
    g_buf[1] = (uint32_t *)((uint8_t *)base + SIZE);
    void *addrs[2] = { g_buf[0], g_buf[1] };
    uint8_t attr[64] __attribute__((aligned(16)));
    memset(attr, 0, sizeof attr);
    sceVideoOutSetBufferAttribute(attr, 0x80000000u /* A8B8G8R8 */, 1 /* linear */, 0, SCR_W, SCR_H, SCR_W);
    int r3 = sceVideoOutRegisterBuffers(g_video, 0, addrs, 2, attr);
    snprintf(b, sizeof b, "pv: RegisterBuffers=%d", r3);
    klog_ext(b);
    if (r3 < 0) return 3;
    klog_ext("pv: pronto");
    return 0;
}

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec * 1e-6;
}

void pv_present(const uint32_t *fb)
{
    static uint32_t row[SCR_W] __attribute__((aligned(16)));
    static int frame = 0, logs = 0, acc = 0;
    static double t_wait = 0, t_conv = 0;
    double t0 = now_ms();

    /* espera o flip anterior terminar (no maximo ~40 ms) para nao escrever no buffer da tela */
    if (g_flips) {
        for (int i = 0; i < 80; i++) {
            struct {
                uint64_t count, processTime, tsc;
                int64_t flipArg;
                uint64_t submitTsc, reserved0;
                int32_t gcQueueNum, flipPendingNum, currentBuffer;
                uint32_t reserved1;
            } st;
            memset(&st, 0, sizeof st);
            if (sceVideoOutGetFlipStatus(g_video, &st) < 0 || st.flipArg >= g_flips) break;
            usleep(500);
        }
    }
    double t1 = now_ms();

    uint32_t *dst = g_buf[g_cur];
    for (int y = 0; y < KF_H; y++) {
        const uint32_t *src = fb + y * KF_W;
        for (int x = 0; x < KF_W; x++) {
            uint32_t p = src[x];                       /* 0xAARRGGBB */
            uint32_t q = 0xff000000u | ((p & 0xffu) << 16) | (p & 0xff00u) | ((p >> 16) & 0xffu); /* 0xAABBGGRR */
            uint32_t *r = row + x * SCALE;
            r[0] = r[1] = r[2] = r[3] = r[4] = r[5] = r[6] = r[7] = q;
        }
        /* 8 linhas iguais, escritas de 16 bytes sem passar pelo cache (memoria de video) */
        for (int k = 0; k < SCALE; k++) {
            __m128i *d = (__m128i *)(dst + (size_t)(y * SCALE + k) * SCR_W);
            const __m128i *sr = (const __m128i *)row;
            for (int i = 0; i < SCR_W / 4; i++) _mm_stream_si128(d + i, _mm_load_si128(sr + i));
        }
    }
    __builtin_ia32_sfence();
    double t2 = now_ms();
    int rf = sceVideoOutSubmitFlip(g_video, g_cur, 1 /* vsync */, ++g_flips);
    if (g_flips == 1) sceSystemServiceHideSplashScreen();
    g_cur ^= 1;

    if (frame < 3) {
        char b[80];
        snprintf(b, sizeof b, "pv: frame %d SubmitFlip=%d", frame, rf);
        klog_ext(b);
    }
    frame++;

    /* tempos medios (ms por quadro) a cada 120 quadros, so as 4 primeiras vezes */
    t_wait += t1 - t0;
    t_conv += t2 - t1;
    if (++acc == 120) {
        if (logs < 4) {
            char b[96];
            snprintf(b, sizeof b, "pv: medias/quadro: espera_flip=%.2f ms, ampliar+copiar=%.2f ms", t_wait / 120, t_conv / 120);
            klog_ext(b);
            logs++;
        }
        acc = 0; t_wait = t_conv = 0;
    }
}

void pv_shutdown(void)
{
    if (g_video >= 0) { sceVideoOutClose(g_video); g_video = -1; }
}
