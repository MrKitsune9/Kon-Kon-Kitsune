/*
 * Kitsune Fly - núcleo do app
 * Autor: Mr.Kitsune9 (raposas, músicas e código originais)
 */
#include "kitsune_core.h"
#include "body_sprites.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define PI 3.14159265f
#define RGB(r, g, b) (0xFF000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

#define FW 36
#define FH 24
#define FOX_X 82
#define HORIZON 88

/* ------------------------------------------------------------------ */
/* Estilos                                                            */
/* ------------------------------------------------------------------ */
typedef struct { uint32_t k, o, d, w, n, p, t; } FoxPal; /* contorno, corpo, sombra, claro, nariz, rosa/detalhe, ponta da cauda */

enum { BG_STARS, BG_PETALS, BG_EMBERS, BG_GRID, BG_SPIRITS };
enum { SKY_CRESCENT, SKY_SUNSET, SKY_MOON_PINK, SKY_SYNTH_SUN, SKY_MOON_BLUE, SKY_MOON_GOLD };
enum { TR_RIBBON, TR_FLAME, TR_TWIN, TR_BEADS, TR_PETALS, TR_AURORA, TR_STRIPES, TR_SHIDE };
enum { W_PULSE, W_TRI, W_SAW };

typedef struct {
    const char *name;
    FoxPal fp;
    int tails;
    float ta0, ta1, tail_rx, tail_ry;   /* ângulos (graus) do leque de caudas */
    uint32_t sky_top, sky_bot;
    int bg, sky, trail_kind;
    uint32_t trail[6];
    /* música */
    int mel, bpm, transpose, wave;
    float duty, drums;
    /* corpo (veja body_sprites.h): qual desenho e as 5 cores dele */
    int body;
    uint32_t bp[5];
} Style;

static const Style STYLES[] = {
    { "CLASSICA",
      { RGB(58, 26, 20), RGB(244, 134, 38), RGB(196, 88, 24), RGB(255, 244, 228), RGB(28, 18, 22), RGB(255, 160, 170), RGB(255, 244, 228) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(8, 8, 34), RGB(40, 22, 84),
      BG_STARS, SKY_CRESCENT, TR_RIBBON,
      { RGB(120, 255, 170), RGB(70, 230, 230), RGB(90, 160, 255), RGB(150, 110, 255), RGB(220, 100, 240), RGB(255, 130, 190) },
      0, 144, 0, W_PULSE, 0.375f, 1.0f,
      BODY_ONIGIRI,
      { RGB(255, 252, 244), RGB(214, 222, 236), RGB(30, 48, 44), RGB(236, 70, 96), RGB(255, 255, 255) } },

    { "FOGO",
      { RGB(70, 16, 12), RGB(255, 112, 28), RGB(205, 52, 20), RGB(255, 224, 140), RGB(30, 14, 14), RGB(255, 200, 90), RGB(255, 236, 150) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(28, 6, 16), RGB(120, 36, 28),
      BG_EMBERS, SKY_SUNSET, TR_FLAME,
      { RGB(255, 240, 120), RGB(255, 196, 50), RGB(255, 140, 30), RGB(255, 90, 30), RGB(220, 50, 40), RGB(160, 30, 60) },
      1, 164, 0, W_PULSE, 0.25f, 1.0f,
      BODY_TAIYAKI,
      { RGB(214, 138, 56), RGB(246, 186, 92), RGB(160, 86, 34), RGB(120, 36, 40), RGB(40, 20, 20) } },

    { "SAKURA",
      { RGB(96, 40, 60), RGB(255, 168, 150), RGB(226, 116, 120), RGB(255, 242, 246), RGB(60, 28, 40), RGB(255, 120, 160), RGB(255, 242, 246) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(52, 26, 72), RGB(150, 84, 128),
      BG_PETALS, SKY_MOON_PINK, TR_PETALS,
      { RGB(255, 240, 245), RGB(255, 215, 230), RGB(255, 190, 215), RGB(255, 160, 200), RGB(235, 130, 180), RGB(200, 100, 160) },
      2, 104, 0, W_TRI, 0.5f, 0.5f,
      BODY_DANGO,
      { RGB(255, 160, 196), RGB(255, 248, 240), RGB(150, 210, 124), RGB(196, 150, 96), RGB(255, 255, 255) } },

    { "YOKAI",
      { RGB(36, 48, 100), RGB(232, 238, 255), RGB(160, 176, 224), RGB(255, 255, 255), RGB(30, 30, 60), RGB(140, 200, 255), RGB(120, 190, 255) },
      3, 18, 58, 9.3f, 3.4f,
      RGB(4, 8, 28), RGB(18, 44, 86),
      BG_SPIRITS, SKY_MOON_BLUE, TR_FLAME,
      { RGB(236, 248, 255), RGB(160, 205, 255), RGB(110, 150, 255), RGB(130, 110, 255), RGB(150, 90, 230), RGB(110, 50, 170) },
      2, 92, -5, W_TRI, 0.5f, 0.35f,
      BODY_CHOCHIN,
      { RGB(222, 56, 70), RGB(150, 26, 56), RGB(28, 20, 36), RGB(255, 196, 96), RGB(255, 250, 220) } },

    { "CINCO CAUDAS",
      { RGB(96, 44, 12), RGB(255, 192, 64), RGB(222, 134, 32), RGB(255, 250, 222), RGB(40, 24, 14), RGB(255, 170, 120), RGB(255, 250, 222) },
      5, 6, 56, 9.f, 2.8f,
      RGB(16, 8, 34), RGB(66, 30, 56),
      BG_STARS, SKY_MOON_GOLD, TR_AURORA,
      { RGB(120, 255, 190), RGB(90, 230, 240), RGB(130, 170, 255), RGB(190, 130, 255), RGB(255, 150, 220), RGB(255, 220, 150) },
      0, 128, 3, W_PULSE, 0.25f, 1.0f,
      BODY_CRISTAL,
      { RGB(150, 120, 255), RGB(226, 214, 255), RGB(84, 64, 200), RGB(255, 255, 255), RGB(255, 255, 255) } },

    { "NEON",
      { RGB(40, 10, 70), RGB(255, 96, 204), RGB(170, 44, 170), RGB(130, 244, 255), RGB(30, 8, 50), RGB(120, 240, 255), RGB(130, 244, 255) },
      1, 35, 35, 9.5f, 4.6f,
      RGB(10, 4, 40), RGB(84, 14, 100),
      BG_GRID, SKY_SYNTH_SUN, TR_STRIPES,
      { RGB(80, 255, 255), RGB(70, 200, 255), RGB(120, 150, 255), RGB(180, 100, 255), RGB(255, 70, 220), RGB(255, 60, 160) },
      3, 118, 0, W_SAW, 0.5f, 1.2f,
      BODY_NUCLEO,
      { RGB(36, 24, 80), RGB(255, 70, 220), RGB(80, 255, 255), RGB(255, 255, 255), RGB(255, 255, 255) } },

    { "SANTUARIO",
      { RGB(80, 16, 32), RGB(252, 244, 240), RGB(214, 190, 204), RGB(255, 255, 255), RGB(60, 20, 30), RGB(230, 60, 76), RGB(230, 60, 76) },
      2, 24, 46, 9.2f, 3.6f,
      RGB(20, 8, 40), RGB(150, 50, 60),
      BG_STARS, SKY_SUNSET, TR_SHIDE,
      { RGB(226, 48, 64), RGB(255, 250, 246), RGB(150, 30, 50), RGB(255, 214, 96), RGB(255, 255, 255), RGB(226, 48, 64) },
      2, 100, 2, W_PULSE, 0.125f, 0.6f,
      BODY_OMAMORI,
      { RGB(226, 48, 64), RGB(255, 214, 96), RGB(110, 22, 40), RGB(255, 255, 255), RGB(255, 170, 170) } },
};
#define NSTYLES ((int)(sizeof STYLES / sizeof STYLES[0]))

/* ------------------------------------------------------------------ */
/* Raposa em pixel art, gerada por formas (sem arquivos de imagem).    */
/* Cada parte (caudas, patas, cabeça, orelhas) é uma camada própria;   */
/* compose_fox() monta o quadro animado: caudas ondulando, galope das  */
/* patas, orelhas que mexem, piscar de olhos, expressões e pelos.      */
/* ------------------------------------------------------------------ */
enum { C_NONE = 0, C_K, C_O, C_D, C_W, C_N, C_P, C_T, C_B1, C_B2, C_B3, C_B4, C_B5 };

#define CW (FW + 8)    /* tela de montagem: sobra de espaço para as partes se mexerem */
#define CH (FH + 10)
#define CX0 4          /* onde o sprite começa dentro dessa tela */
#define CY0 6

typedef uint8_t Layer[FH][FW];
static Layer L_tail[5], L_body, L_leg[4], L_head, L_ear[2];
static uint8_t (*T)[FW];            /* camada que ell()/tri() estão pintando agora */
static uint8_t fox[FH][FW];         /* pose parada (ícone e testes) */
static uint32_t foxpal[16];
static int cur_tails = 1;

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static uint32_t hash2(int a, int b);
static uint32_t lerp_c(uint32_t a, uint32_t b, float k);

/* elipse girada; u,v em [-1,1] permitem pintar só uma parte dela */
static void ell(float cx, float cy, float rx, float ry, float ang,
                float umin, float umax, float vmin, float vmax, uint8_t c)
{
    float a = ang * PI / 180.f, ca = cosf(a), sa = sinf(a);
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float u = (dx * ca + dy * sa) / rx;
            float v = (-dx * sa + dy * ca) / ry;
            if (u * u + v * v <= 1.f && u >= umin && u <= umax && v >= vmin && v <= vmax)
                T[y][x] = c;
        }
}

static void tri(float x0, float y0, float x1, float y1, float x2, float y2, uint8_t c)
{
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float d1 = (px - x1) * (y0 - y1) - (x0 - x1) * (py - y1);
            float d2 = (px - x2) * (y1 - y2) - (x1 - x2) * (py - y2);
            float d3 = (px - x0) * (y2 - y0) - (x2 - x0) * (py - y0);
            int neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
            int pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
            if (!(neg && pos)) T[y][x] = c;
        }
}

typedef struct { float t, speed, vy; int mood, blink; } FoxPose;   /* mood: 0 normal, 1 feliz, 2 dor */

static void cv_put(uint8_t cv[CH][CW], int x, int y, uint8_t c)
{
    if (c && x >= 0 && y >= 0 && x < CW && y < CH) cv[y][x] = c;
}

static void blit_layer(uint8_t cv[CH][CW], uint8_t (*L)[FW], int dx, int dy)
{
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) cv_put(cv, CX0 + x + dx, CY0 + y + dy, L[y][x]);
}

static void blit_leg(uint8_t cv[CH][CW], int i, float g, float sp, int by)
{
    static const float LP[4] = { 0.f, PI, 1.6f, PI + 1.6f };   /* trás perto, frente perto, trás longe, frente longe */
    float a = g + LP[i];
    int dx = (int)lroundf(sinf(a) * (1.2f + 1.0f * sp));
    int dy = -(int)lroundf(fmaxf(0.f, cosf(a)) * (1.0f + 1.2f * sp));
    blit_layer(cv, L_leg[i], dx, dy + by);
}

static void compose_fox(uint8_t cv[CH][CW], const FoxPose *p)
{
    const float t = p->t, sp = p->speed;
    memset(cv, 0, (size_t)CH * CW);

    /* caudas: cada uma ondula com a sua fase; mais rápido e mais largo quando a raposa voa rápido */
    const float amp = 1.5f + 1.6f * sp;
    for (int i = 0; i < cur_tails; i++)
        for (int y = 0; y < FH; y++)
            for (int x = 0; x < FW; x++) {
                uint8_t c = L_tail[i][y][x];
                if (!c) continue;
                float k = clampf((16.f - x) / 18.f, 0.f, 1.3f);
                float ph = t * (5.5f + 2.5f * sp) + (16.f - x) * 0.42f + i * 1.25f;
                cv_put(cv, CX0 + x, CY0 + y + (int)lroundf(amp * k * sinf(ph)), c);
            }

    /* galope: as patas se alternam; corpo e cabeça balançam em ritmos diferentes */
    const float g = t * (7.f + 5.f * sp);
    const int by = (int)lroundf(sinf(g * 2.f) * 0.6f);
    const int pitch = (int)lroundf(clampf(p->vy * 0.012f, -1.f, 1.f));
    const int hdy = (int)lroundf(sinf(g * 2.f + 1.f) * 0.8f) + pitch;
    blit_leg(cv, 2, g, sp, by);
    blit_leg(cv, 3, g, sp, by);
    blit_layer(cv, L_body, 0, by);
    blit_leg(cv, 0, g, sp, by);
    blit_leg(cv, 1, g, sp, by);
    blit_layer(cv, L_head, 0, hdy);

    /* orelhas: balançam, deitam para trás com a velocidade e dão "tiques" de vez em quando */
    for (int e = 0; e < 2; e++) {
        float P = 2.7f + 0.8f * e, tt = t + e * 1.3f;
        int cyc = (int)(tt / P);
        float u = (tt - cyc * P) / P, flick = 0.f;
        if (u < 0.09f && (hash2(cyc, e + 11) % 3u) == 0) flick = -3.2f * sinf(PI * u / 0.09f);
        float tilt = 0.8f * sinf(t * 2.3f + e * 1.7f) - 1.8f * sp + flick;
        for (int y = 0; y < FH; y++)
            for (int x = 0; x < FW; x++) {
                uint8_t c = L_ear[e][y][x];
                if (!c) continue;
                int sh = (y <= 9) ? (int)lroundf((9 - y) * tilt / 7.f) : 0;
                cv_put(cv, CX0 + x + sh, CY0 + y + hdy, c);
            }
    }

    /* rosto: olho (aberto, piscando, feliz ou de dor), nariz, boca e bochecha */
#define FPX(px, py, col) cv_put(cv, CX0 + (px), CY0 + (py) + hdy, (col))
    if (p->mood == 2) { FPX(29, 10, C_N); FPX(30, 11, C_N); FPX(29, 12, C_N); }
    else if (p->mood == 1) { FPX(29, 11, C_N); FPX(30, 10, C_N); FPX(31, 11, C_N); }
    else if (p->blink) { FPX(29, 11, C_N); FPX(30, 11, C_N); }
    else { FPX(29, 10, C_N); FPX(30, 10, C_N); FPX(29, 11, C_N); FPX(30, 11, C_N); FPX(29, 10, C_W); }
    FPX(34, 13, C_N);
    if (p->mood == 1) { FPX(32, 15, C_N); FPX(33, 15, C_N); FPX(33, 16, C_P); FPX(29, 13, C_P); FPX(30, 13, C_P); }
    else if (p->mood == 2) { FPX(32, 15, C_N); }
    else { FPX(32, 15, C_D); FPX(33, 15, C_D); }
#undef FPX

    /* pelos ao vento: de vez em quando um pixel de pelo "escapa" para trás e para cima nas bordas */
    uint8_t src[CH][CW];
    memcpy(src, cv, sizeof src);
    const int tick = (int)(t * 12.f);
    for (int y = 0; y < CH - 1; y++)
        for (int x = 0; x < CW - 1; x++) {
            if (src[y][x]) continue;
            uint8_t r = src[y][x + 1], d = src[y + 1][x];
            if ((r == C_O || r == C_W || r == C_T) && hash2(tick * 131 + x, y) % 11u == 0) cv[y][x] = r;
            else if ((d == C_O || d == C_T) && hash2(tick * 71 + x, y + 977) % 19u == 0) cv[y][x] = d;
        }

    /* contorno: todo pixel vazio encostado na raposa vira contorno */
    memcpy(src, cv, sizeof src);
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            if (src[y][x]) continue;
            int near = (x > 0 && src[y][x - 1]) || (x < CW - 1 && src[y][x + 1]) ||
                       (y > 0 && src[y - 1][x]) || (y < CH - 1 && src[y + 1][x]);
            if (near) cv[y][x] = C_K;
        }

    /* bigodes: balançam fininhos na frente do focinho (por cima do contorno) */
    int wy = (int)lroundf(sinf(t * 9.f) * 0.8f);
    cv_put(cv, CX0 + 36, CY0 + 13 + hdy + wy, C_W);
    cv_put(cv, CX0 + 37, CY0 + 12 + hdy + wy, C_W);
    cv_put(cv, CX0 + 36, CY0 + 15 + hdy - wy, C_W);
    cv_put(cv, CX0 + 37, CY0 + 16 + hdy - wy, C_W);
}

/* cores do corpo que pulsam: chama do lampião, núcleo de energia, brilho do cristal */
static void body_anim(const Style *s, float t)
{
    for (int i = 0; i < 5; i++) foxpal[C_B1 + i] = s->bp[i];
    switch (s->body) {
    case BODY_CHOCHIN: {
        float k = 0.5f + 0.5f * sinf(t * 9.f) * sinf(t * 3.7f);
        foxpal[C_B4] = lerp_c(s->bp[3], s->bp[4], k);
        break; }
    case BODY_NUCLEO: {
        float k = 0.5f + 0.5f * sinf(t * 5.f);
        foxpal[C_B3] = lerp_c(s->bp[2], s->bp[3], k * 0.6f);
        foxpal[C_B2] = lerp_c(s->bp[1], s->bp[2], 0.5f - 0.5f * k);
        break; }
    case BODY_CRISTAL: {
        float k = 0.5f + 0.5f * sinf(t * 4.f);
        foxpal[C_B4] = lerp_c(s->bp[1], s->bp[3], k);
        break; }
    default: break;
    }
}

static void build_fox(const Style *s)
{
    foxpal[0] = 0;
    foxpal[C_K] = s->fp.k; foxpal[C_O] = s->fp.o; foxpal[C_D] = s->fp.d; foxpal[C_W] = s->fp.w;
    foxpal[C_N] = s->fp.n; foxpal[C_P] = s->fp.p; foxpal[C_T] = s->fp.t;
    memset(L_tail, 0, sizeof L_tail); memset(L_body, 0, sizeof L_body); memset(L_leg, 0, sizeof L_leg);
    memset(L_head, 0, sizeof L_head); memset(L_ear, 0, sizeof L_ear);
    cur_tails = s->tails;

    /* caudas em leque: cada uma é uma elipse presa ao fim das costas */
    const float px = 16.f, py = 16.3f;
    for (int i = 0; i < s->tails; i++) {
        float a = (s->tails == 1) ? s->ta0 : s->ta0 + (s->ta1 - s->ta0) * i / (float)(s->tails - 1);
        float ar = a * PI / 180.f;
        float cx = px - s->tail_rx * cosf(ar), cy = py - s->tail_rx * sinf(ar);
        T = L_tail[i];
        ell(cx, cy, s->tail_rx, s->tail_ry, a, -1, 1, -1, 1, C_O);
        ell(cx, cy, s->tail_rx, s->tail_ry, a, -1, -0.45f, -1, 1, C_T);
        ell(cx, cy, s->tail_rx, s->tail_ry, a, -0.45f, 1, s->tails > 3 ? 0.05f : 0.45f, 1, C_D);
    }

    /* corpo: o desenho vem de body_sprites.h (a raposa "voa" montada nele) */
    for (int i = 0; i < 5; i++) foxpal[C_B1 + i] = s->bp[i];
    for (int y = 0; y < BODY_H; y++)
        for (int x = 0; x < BODY_W; x++) {
            char ch = BODY_ART[s->body][y][x];
            uint8_t c = 0;
            switch (ch) {
            case '1': case '2': case '3': case '4': case '5': c = (uint8_t)(C_B1 + (ch - '1')); break;
            case 'k': c = C_K; break; case 'o': c = C_O; break; case 'd': c = C_D; break;
            case 'w': c = C_W; break; case 'n': c = C_N; break; case 'p': c = C_P; break;
            case 't': c = C_T; break;
            default: break;
            }
            int X = BODY_X0 + x, Y = BODY_Y0 + y;
            if (c && X >= 0 && Y >= 0 && X < FW && Y < FH) L_body[Y][X] = c;
        }

    /* patas esticadas: [0] trás perto, [1] frente perto, [2] trás longe, [3] frente longe (as longes são mais escuras) */
    T = L_leg[0];
    ell(10.5f, 20.5f, 4.f, 1.7f, -12, -1, 1, -1, 1, C_D);
    ell(10.5f, 20.5f, 4.f, 1.7f, -12, -1, -0.55f, -1, 1, C_W);
    T = L_leg[1];
    ell(23.5f, 20.5f, 3.8f, 1.7f, 12, -1, 1, -1, 1, C_D);
    ell(23.5f, 20.5f, 3.8f, 1.7f, 12, 0.55f, 1, -1, 1, C_W);
    T = L_leg[2];
    ell(8.4f, 19.6f, 4.f, 1.7f, -12, -1, 1, -1, 1, C_D);
    T = L_leg[3];
    ell(25.3f, 19.6f, 3.8f, 1.7f, 12, -1, 1, -1, 1, C_D);

    /* cabeça, bochecha clara e focinho */
    T = L_head;
    ell(27, 12, 6.5f, 5.f, 0, -1, 1, -1, 1, C_O);
    ell(27, 12, 6.5f, 5.f, 0, -0.3f, 1, 0.3f, 1, C_W);
    ell(31.5f, 13.5f, 3.6f, 2.3f, 0, -1, 1, -1, 1, C_W);

    /* orelhas */
    T = L_ear[0];
    tri(22, 9, 27, 8, 23.5f, 2, C_O);
    tri(23.6f, 8, 25.8f, 7.6f, 24.1f, 4.6f, C_P);
    T = L_ear[1];
    tri(28, 8, 32, 9.5f, 30.5f, 2, C_O);
    tri(29.2f, 7.6f, 30.8f, 8.2f, 30.3f, 4.6f, C_P);

    /* pose parada para o ícone e os testes */
    static uint8_t cv[CH][CW];
    FoxPose neutral = { 0.f, 0.f, 0.f, 0, 0 };
    compose_fox(cv, &neutral);
    for (int y = 0; y < FH; y++)
        for (int x = 0; x < FW; x++) fox[y][x] = cv[CY0 + y][CX0 + x];
}

void kf_fox_size(int *w, int *h) { *w = FW; *h = FH; }
uint32_t kf_fox_pixel(int x, int y) { return foxpal[fox[y][x]]; }

/* ------------------------------------------------------------------ */
/* Estado                                                             */
/* ------------------------------------------------------------------ */
#define NSTARS 96
#define NSPARK 48

typedef struct { float x, y, speed, vy, phase; int layer; } Star;
typedef struct { float x, y, life, maxlife; } Spark;

/* minigame: objetos que cruzam a tela e efeitos de "pop" ao coletar */
#define NOBJ 28
#define NPOP 10
enum { GS_OFF = 0, GS_TITLE, GS_PLAY, GS_OVER };
typedef struct { int on, kind; float x, y, vx, vy, r, ph; } Obj;   /* kind: 0 asteroide, 1 estrela, 2 coração, 3 cometa */
typedef struct { float x, y, t; } Pop;

/* tipos dos objetos do minigame (Obj.kind) */
#define K_AST    0
#define K_STAR   1
#define K_HEART  2
#define K_COMET  3
#define K_SHIELD 4   /* escudo: aguenta uma batida */
#define K_MAGNET 5   /* ímã: puxa as estrelas */
#define K_X2     6   /* pontos em dobro */
#define K_SLOW   7   /* câmera lenta */
#define K_BLAST  8   /* fogo-fátuo: limpa a tela */

#define NWISP 3
#define NFX 72
#define NSL 16
typedef struct { float x, y, vx, vy; } Wisp;                       /* vagalume amigo */
typedef struct { float x, y, vx, vy, life, maxlife; uint32_t c; } Fx;  /* faísca */
typedef struct { float x, y, len, spd; } SLine;                    /* linha de velocidade */

static struct {
    float t, banner;
    int style, pending, credits, paused;
    float spark_acc;
    uint32_t rng;
    Star stars[NSTARS];
    Spark sp[NSPARK];

    /* minigame */
    int gs, p_game, p_act, lives, orbs, level, best, newbest, hidx;
    float gx, gy, gvx, gvy, ix, iy, inv, shake, flash, spawn_t, sc_f, lvl_banner, hacc;
    float hist[256];
    Obj ob[NOBJ];
    Pop pop[NPOP];

    /* vida extra: velocidade, itens, expressões e enfeites do cenário */
    float gt, vis, wmul, tp, happy, hurt, item_cd, boom, shoot_t;
    int dif, bests[3];
    float sh_t, mg_t, x2_t, sl_t;
    int bonus;
    Wisp wi[NWISP];
    Fx fx[NFX];
    SLine sl[NSL];
    struct { int on; float x, y, vx, vy, life; } shoot;
    struct { float x, y, r; int pal, ring; } planet;
} G;

static const Style *ST = &STYLES[0];

static uint32_t rnd(void)
{
    uint32_t x = G.rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return G.rng = x;
}
static float rndf(void) { return (rnd() & 0xFFFFFF) / 16777216.f; }

static uint32_t hash2(int a, int b)
{
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* ------------------------------------------------------------------ */
/* Áudio (chiptune sintetizado por código)                            */
/* ------------------------------------------------------------------ */
static struct { double pl, pb, pk; uint32_t noise; int64_t n; int sfx; double st, sp; } A;

static void sfx(int k) { A.sfx = k; A.st = 0.0; A.sp = 0.0; }

/* 4 melodias originais de 32 colcheias (0 = pausa), com baixo e bumbo próprios */
static const uint8_t LEADS[4][32] = {
    { 69, 72, 76, 72, 74, 72, 69, 67,   69, 72, 76, 79, 76, 74, 72, 69,
      67, 71, 74, 71, 72, 69, 67, 64,   64, 67, 69, 72, 71, 69, 67, 0 },
    { 74, 0, 77, 74, 81, 0, 77, 74,     72, 0, 76, 72, 79, 0, 76, 72,
      70, 0, 74, 70, 77, 0, 74, 70,     69, 72, 76, 0, 74, 72, 69, 0 },
    { 78, 0, 81, 0, 83, 81, 78, 0,      76, 0, 78, 0, 81, 78, 76, 0,
      74, 0, 76, 0, 78, 76, 74, 0,      69, 0, 73, 76, 74, 0, 0, 0 },
    { 69, 72, 76, 72, 69, 72, 76, 72,   65, 69, 72, 69, 65, 69, 72, 69,
      67, 71, 74, 71, 67, 71, 74, 71,   64, 67, 71, 67, 64, 67, 71, 76 },
};
static const uint8_t BASS_ROOT[4][4] = { { 45, 41, 43, 40 }, { 38, 36, 34, 33 }, { 38, 35, 43, 45 }, { 45, 41, 43, 40 } };
static const int8_t BASS_OFF[4][8] = {
    { 0, 0, 12, 0, 0, 0, 7, 12 }, { 0, 0, 12, 0, 0, 12, 0, 7 },
    { 0, 0, 0, 0, 7, 7, 0, 0 },   { 0, 12, 0, 12, 0, 12, 0, 12 },
};
static const uint8_t KICK_MASK[4] = { 0x11, 0x59, 0x11, 0x55 };

static double note_freq(int m) { return 440.0 * pow(2.0, (m - 69) / 12.0); }

void kf_audio(int16_t *out, int frames)
{
    if (G.paused) { memset(out, 0, (size_t)frames * 4); return; }

    const Style *st = ST;
    const double step_len = KF_AUDIO_RATE * 60.0 / st->bpm / 2.0; /* colcheias */
    const double lead_vol = st->wave == W_PULSE ? 0.12 : st->wave == W_TRI ? 0.20 : 0.09;

    for (int i = 0; i < frames; i++) {
        double s = (double)A.n / step_len;
        int abs_step = (int)s;
        double frac = s - abs_step;
        int step = abs_step % 32;
        int bar = step / 8;
        double tsec = frac * step_len / KF_AUDIO_RATE;
        double mix = 0.0;

        /* lead */
        int m = LEADS[st->mel][step];
        if (m) {
            A.pl += note_freq(m + st->transpose) / KF_AUDIO_RATE;
            A.pl -= floor(A.pl);
            double env = 1.0 - frac * 0.8;
            if (frac > 0.9) env *= (1.0 - frac) * 10.0;
            double w;
            if (st->wave == W_PULSE) w = A.pl < st->duty ? 1.0 : -1.0;
            else if (st->wave == W_TRI) w = 4.0 * fabs(A.pl - 0.5) - 1.0;
            else w = 2.0 * A.pl - 1.0;
            mix += w * lead_vol * env;
        }

        /* baixo: triangular */
        int bm = BASS_ROOT[st->mel][bar] + BASS_OFF[st->mel][step & 7] + st->transpose;
        A.pb += note_freq(bm) / KF_AUDIO_RATE;
        A.pb -= floor(A.pb);
        double tri_w = 4.0 * fabs(A.pb - 0.5) - 1.0;
        double benv = (frac > 0.92) ? (1.0 - frac) * 12.5 : 1.0;
        mix += tri_w * 0.20 * benv;

        /* bumbo */
        if ((KICK_MASK[st->mel] >> (step & 7)) & 1) {
            if (tsec < 0.14) {
                double f = 45.0 + 90.0 * exp(-tsec * 35.0);
                A.pk += f / KF_AUDIO_RATE;
                mix += sin(2.0 * 3.14159265358979 * A.pk) * exp(-tsec * 22.0) * 0.34 * st->drums;
            }
        } else {
            A.pk = 0.0;
        }

        /* chimbal nas colcheias ímpares */
        if ((step & 1) && tsec < 0.04) {
            A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
            double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
            mix += nz * exp(-tsec * 120.0) * 0.07 * st->drums;
        }

        /* efeitos sonoros do minigame */
        if (A.sfx) {
            const double t = A.st;
            double v = 0.0, f = 0.0;
            switch (A.sfx) {
            case 1: /* estrela */
                f = t < 0.07 ? 988.0 : 1319.0;
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.5 ? 1.0 : -1.0) * 0.13 * (1.0 - t / 0.16);
                if (t > 0.16) A.sfx = 0;
                break;
            case 2: { /* batida */
                A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
                double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
                A.sp += (110.0 * exp(-t * 4.0)) / KF_AUDIO_RATE;
                v = nz * 0.22 * exp(-t * 9.0) + sin(2.0 * 3.14159265358979 * A.sp) * 0.25 * exp(-t * 7.0);
                if (t > 0.4) A.sfx = 0;
                break;
            }
            case 3: /* fim de jogo */
                f = 392.0 * (1.0 - 0.6 * t);
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (4.0 * fabs(A.sp - 0.5) - 1.0) * 0.18 * (1.0 - t);
                if (t > 1.0) A.sfx = 0;
                break;
            case 4: /* coração */
                f = t < 0.08 ? 659.0 : (t < 0.16 ? 880.0 : 1319.0);
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.5 ? 1.0 : -1.0) * 0.12 * (1.0 - t / 0.26);
                if (t > 0.26) A.sfx = 0;
                break;
            case 6: /* item: arpejo brilhante subindo */
                f = t < 0.06 ? 659.0 : (t < 0.12 ? 784.0 : (t < 0.18 ? 988.0 : (t < 0.24 ? 1319.0 : 1568.0)));
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.5 ? 1.0 : -1.0) * 0.12 * (1.0 - t / 0.38);
                if (t > 0.38) A.sfx = 0;
                break;
            case 7: { /* escudo estourando / fogo-fátuo */
                A.noise ^= A.noise << 13; A.noise ^= A.noise >> 17; A.noise ^= A.noise << 5;
                double nz = ((A.noise & 0xFFFF) / 32768.0) - 1.0;
                A.sp += (900.0 * exp(-t * 7.0) + 120.0) / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = sin(2.0 * 3.14159265358979 * A.sp) * 0.2 * exp(-t * 6.0) + nz * 0.1 * exp(-t * 14.0);
                if (t > 0.4) A.sfx = 0;
                break;
            }
            default: /* fase nova */
                f = t < 0.08 ? 523.0 : (t < 0.16 ? 659.0 : (t < 0.24 ? 784.0 : 1047.0));
                A.sp += f / KF_AUDIO_RATE; A.sp -= floor(A.sp);
                v = (A.sp < 0.25 ? 1.0 : -1.0) * 0.12 * (1.0 - t / 0.34);
                if (t > 0.32) A.sfx = 0;
                break;
            }
            mix += v;
            A.st += 1.0 / KF_AUDIO_RATE;
        }

        if (mix > 0.95) mix = 0.95;
        if (mix < -0.95) mix = -0.95;
        int16_t v = (int16_t)(mix * 30000.0);
        out[i * 2] = v;
        out[i * 2 + 1] = v;
        A.n++;
    }
}

/* ------------------------------------------------------------------ */
/* Texto: fonte 3x5 (letras sem acento)                               */
/* ------------------------------------------------------------------ */
static const char GCH[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.- !,";
static const char *GLY[] = {
    "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227",
    "11152", "55655", "44447", "57755", "65555", "25552", "65644", "25573", "65655",
    "34216", "72222", "55557", "55552", "55775", "55255", "55222", "71247",
    "75557", "26227", "61247", "61216", "55711", "74616", "34757", "71222", "75757", "75716",
    "02020", "00002", "00700", "00000", "22202", "00024",
};

static inline void put(uint32_t *fb, int x, int y, uint32_t c)
{
    if (x >= 0 && y >= 0 && x < KF_W && y < KF_H) fb[y * KF_W + x] = c;
}

static inline void blend(uint32_t *fb, int x, int y, uint32_t c, float a)
{
    if (x < 0 || y < 0 || x >= KF_W || y >= KF_H || a <= 0.f) return;
    if (a > 1.f) a = 1.f;
    uint32_t d = fb[y * KF_W + x];
    int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
    int sr = (c >> 16) & 255, sg = (c >> 8) & 255, sb = c & 255;
    put(fb, x, y, RGB(dr + (int)((sr - dr) * a), dg + (int)((sg - dg) * a), db + (int)((sb - db) * a)));
}

static uint32_t lerp_c(uint32_t a, uint32_t b, float k)
{
    int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
    int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
    return RGB(ar + (int)((br - ar) * k), ag + (int)((bg - ag) * k), ab + (int)((bb - ab) * k));
}

static void draw_glyph(uint32_t *fb, int x, int y, int sc, uint32_t col, char ch)
{
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    const char *p = strchr(GCH, ch);
    if (!p || !ch) return;
    const char *g = GLY[p - GCH];
    for (int r = 0; r < 5; r++) {
        int bits = g[r] - '0';
        for (int c = 0; c < 3; c++)
            if (bits & (4 >> c))
                for (int dy = 0; dy < sc; dy++)
                    for (int dx = 0; dx < sc; dx++)
                        put(fb, x + c * sc + dx, y + r * sc + dy, col);
    }
}

static int text_w(const char *s, int sc) { return (int)strlen(s) * 4 * sc - sc; }

static void draw_text(uint32_t *fb, int x, int y, int sc, uint32_t col, const char *s)
{
    for (; *s; s++, x += 4 * sc) draw_glyph(fb, x, y, sc, col, *s);
}

static void draw_text_shadow(uint32_t *fb, int x, int y, int sc, uint32_t col, const char *s)
{
    draw_text(fb, x + 1, y + 1, sc, RGB(10, 6, 30), s);
    draw_text(fb, x, y, sc, col, s);
}

static void draw_text_center(uint32_t *fb, int y, int sc, uint32_t col, const char *s)
{
    draw_text_shadow(fb, (KF_W - text_w(s, sc)) / 2, y, sc, col, s);
}

/* ------------------------------------------------------------------ */
/* Estilo atual                                                       */
/* ------------------------------------------------------------------ */
static int fox_x(void) { return G.gs ? (int)G.gx : FOX_X; }

/* altura do centro do rastro na coluna x. No jogo ele segue o caminho que a raposa fez */
static float trail_y(float x)
{
    if (G.gs) {
        int d = (int)((float)fox_x() + 12.f - x);
        if (d < 0) d = 0;
        if (d > 255) d = 255;
        return G.hist[(G.hidx - d) & 255] + 2.f * sinf((x + G.tp) * 0.07f);
    }
    return 66.f + 4.f * sinf((x + G.tp) * 0.07f);
}

static void apply_style(int i)
{
    G.style = i;
    ST = &STYLES[i];
    build_fox(ST);
    for (int k = 0; k < NSTARS; k++) {
        Star *s = &G.stars[k];
        switch (ST->bg) {
        case BG_PETALS: s->vy = (s->layer == 0) ? 0.f : 6.f + 9.f * s->layer; break;
        case BG_EMBERS: s->vy = (s->layer == 0) ? 0.f : -(8.f + 12.f * s->layer); break;
        case BG_SPIRITS: s->vy = (s->layer == 0) ? 0.f : -(3.f + 3.f * s->layer); break;
        default: s->vy = 0.f; break;
        }
    }
    A.n = 0;
    A.pk = 0.0;
    G.banner = 1.8f;
}

/* ------------------------------------------------------------------ */
/* Minigame escondido (botão Options)                                 */
/* ------------------------------------------------------------------ */
static int game_score(void) { return (int)G.sc_f + G.orbs * 10 + G.bonus; }

/* fator de velocidade: começa em 1.0 e sobe aos poucos com o tempo de jogo e a fase */
typedef struct {
    const char *name;
    float f0, grow, cap;     /* velocidade inicial, ganho por segundo, teto */
    int lives, maxlives;
    float spawn, items;      /* multiplicadores: intervalo entre obstáculos, espera entre itens */
    int comet_lvl;           /* fase em que os cometas aparecem */
    uint32_t col;
} Diff;
static const Diff DIFS[3] = {
    { "FACIL",   1.45f, 0.010f, 2.8f, 4, 5, 1.20f, 0.75f, 3, RGB(110, 255, 170) },
    { "NORMAL",  1.90f, 0.014f, 3.3f, 3, 5, 1.00f, 1.00f, 2, RGB(255, 226, 110) },
    { "DIFICIL", 2.40f, 0.020f, 4.0f, 2, 4, 0.78f, 1.35f, 1, RGB(255, 90, 100) },
};
#define DF (DIFS[G.dif])

static float game_factor(void)
{
    float f = DF.f0 + DF.grow * G.gt + 0.04f * (float)(G.level - 1);
    return f > DF.cap ? DF.cap : f;
}
static float game_speed(void) { return 105.f * game_factor(); }

static const uint32_t PU_COL[5] = {
    RGB(110, 200, 255), RGB(255, 90, 110), RGB(255, 214, 80), RGB(150, 150, 255), RGB(190, 120, 255)
};

static void game_reset_trail(void)
{
    for (int i = 0; i < 256; i++) G.hist[i] = G.gy + 15.f;
}

static void game_reset_state(void)
{
    G.gt = 0.f; G.bonus = 0;
    G.sh_t = G.mg_t = G.x2_t = G.sl_t = 0.f;
    G.item_cd = 7.f; G.boom = 0.f; G.happy = 0.f; G.hurt = 0.f;
    memset(G.fx, 0, sizeof G.fx);
}

static void game_toggle(void)
{
    if (G.gs) { G.gs = GS_OFF; game_reset_state(); return; }
    G.gs = GS_TITLE;
    G.credits = 0;
    G.gx = FOX_X; G.gy = 51.f; G.gvx = 0.f; G.gvy = 0.f;
    G.inv = 0.f; G.shake = 0.f; G.flash = 0.f;
    memset(G.ob, 0, sizeof G.ob);
    memset(G.pop, 0, sizeof G.pop);
    game_reset_state();
    game_reset_trail();
}

static void game_start(void)
{
    G.gs = GS_PLAY;
    G.lives = DF.lives; G.orbs = 0; G.level = 1; G.sc_f = 0.f; G.newbest = 0;
    G.inv = 0.f; G.shake = 0.f; G.flash = 0.f;
    G.spawn_t = 1.2f; G.lvl_banner = 1.6f;
    G.gx = 28.f; G.gy = 51.f; G.gvx = 0.f; G.gvy = 0.f;
    memset(G.ob, 0, sizeof G.ob);
    memset(G.pop, 0, sizeof G.pop);
    game_reset_state();
    game_reset_trail();
}

static Obj *obj_new(void)
{
    for (int i = 0; i < NOBJ; i++)
        if (!G.ob[i].on) { memset(&G.ob[i], 0, sizeof(Obj)); G.ob[i].on = 1; return &G.ob[i]; }
    return NULL;
}

static void add_pop(float x, float y)
{
    for (int i = 0; i < NPOP; i++)
        if (G.pop[i].t <= 0.f) { G.pop[i].x = x; G.pop[i].y = y; G.pop[i].t = 0.35f; return; }
}

/* faíscas que saem de um ponto (coleta, batida, explosão) */
static void add_burst(float x, float y, int n, uint32_t c, float spd)
{
    for (int k = 0; k < n; k++)
        for (int i = 0; i < NFX; i++)
            if (G.fx[i].life <= 0.f) {
                float a = rndf() * 6.2832f, v = spd * (0.4f + 0.6f * rndf());
                G.fx[i].x = x; G.fx[i].y = y;
                G.fx[i].vx = cosf(a) * v; G.fx[i].vy = sinf(a) * v;
                G.fx[i].maxlife = G.fx[i].life = 0.35f + 0.4f * rndf();
                G.fx[i].c = c;
                break;
            }
}

static void spawn_item(float sp, float ymin, float ymax)
{
    Obj *o = obj_new();
    if (!o) return;
    int k = K_SHIELD + (int)(rnd() % 5u);
    if (k == K_SHIELD && G.sh_t > 0.f) k = K_MAGNET;   /* não oferece escudo se já tem um */
    o->kind = k; o->x = KF_W + 8.f; o->y = ymin + 6.f + rndf() * (ymax - ymin - 12.f);
    o->vx = -sp; o->r = 5.f; o->ph = rndf() * 6.28f;
    G.item_cd = (9.f + 5.f * rndf()) * DF.items;
}

static void spawn(void)
{
    const float sp = game_speed();
    const float ymin = 18.f, ymax = KF_H - 22.f;

    if (G.item_cd <= 0.f && rndf() < 0.22f) { spawn_item(sp, ymin, ymax); return; }

    const float r = rndf();
    if (r < 0.36f) {                                   /* fileira de estrelas */
        int n = 3 + (int)(rnd() % 3);
        float y0 = ymin + 8.f + rndf() * (ymax - ymin - 16.f), amp = rndf() * 9.f;
        for (int k = 0; k < n; k++) {
            Obj *o = obj_new();
            if (!o) return;
            o->kind = K_STAR; o->x = KF_W + 8.f + k * 13.f; o->y = y0 + sinf(k * 0.9f) * amp;
            o->vx = -sp; o->r = 3.f; o->ph = rndf() * 6.28f;
        }
    } else if (r < 0.39f && G.lives < DF.maxlives) {             /* coração (vida extra) */
        Obj *o = obj_new();
        if (!o) return;
        o->kind = K_HEART; o->x = KF_W + 8.f; o->y = ymin + rndf() * (ymax - ymin);
        o->vx = -sp; o->r = 4.f;
    } else if (r > 0.86f && G.level >= DF.comet_lvl) {            /* cometa rápido */
        Obj *o = obj_new();
        if (!o) return;
        o->kind = K_COMET; o->x = KF_W + 8.f; o->y = ymin + rndf() * (ymax - ymin);
        o->vx = -sp * 2.3f; o->r = 2.5f;
    } else {                                            /* asteroides */
        int n = (G.level >= 4 && (rnd() % 3) == 0) ? 2 : 1;
        for (int k = 0; k < n; k++) {
            Obj *o = obj_new();
            if (!o) return;
            o->kind = K_AST; o->r = 4.f + rndf() * 5.f; o->x = KF_W + 10.f + k * 26.f;
            o->y = ymin + rndf() * (ymax - ymin);
            o->vx = -sp * (0.8f + rndf() * 0.3f);
            o->vy = G.level >= 3 ? (rndf() - 0.5f) * 16.f : 0.f;
            o->ph = rndf() * 6.28f;
        }
    }
}

static void pickup_item(const Obj *o)
{
    const uint32_t c = PU_COL[o->kind - K_SHIELD];
    add_pop(o->x, o->y);
    add_burst(o->x, o->y, 14, c, 70.f);
    G.happy = 1.0f;
    switch (o->kind) {
    case K_SHIELD: G.sh_t = 20.f; sfx(6); break;
    case K_MAGNET: G.mg_t = 9.f; sfx(6); break;
    case K_X2: G.x2_t = 10.f; sfx(6); break;
    case K_SLOW: G.sl_t = 5.f; sfx(6); break;
    default:   /* fogo-fátuo: queima asteroides e cometas da tela */
        for (int i = 0; i < NOBJ; i++) {
            Obj *q = &G.ob[i];
            if (q->on && (q->kind == K_AST || q->kind == K_COMET)) {
                add_burst(q->x, q->y, 6, RGB(190, 120, 255), 50.f);
                G.sc_f += 5.f;
                q->on = 0;
            }
        }
        G.boom = 0.6f;
        sfx(7);
        break;
    }
}

static void game_update(float dt)
{
    const float f = game_factor();

    /* entrada e movimento da raposa (com um pouco de inércia; ela fica mais ágil junto com o jogo) */
    float ix = G.ix, iy = G.iy;
    if (G.gs != GS_PLAY) { ix = 0.f; iy = 0.f; }
    float mag = sqrtf(ix * ix + iy * iy);
    if (mag > 1.f) { ix /= mag; iy /= mag; }
    const float ease = 1.f - expf(-12.f * dt);
    const float vmax = 120.f + 22.f * f;
    G.gvx += (ix * vmax - G.gvx) * ease;
    G.gvy += (iy * vmax - G.gvy) * ease;
    G.gx = clampf(G.gx + G.gvx * dt, 6.f, 150.f);
    G.gy = clampf(G.gy + G.gvy * dt, 12.f, 100.f);
    if (G.gs == GS_TITLE) G.gy = 51.f + 3.f * sinf(G.t * 2.f);

    /* histórico de altura: é ele que faz o rastro seguir a raposa (e rolar na velocidade do jogo) */
    G.hacc += dt * 70.f * G.vis;
    while (G.hacc >= 1.f) {
        G.hacc -= 1.f;
        G.hidx = (G.hidx + 1) & 255;
        G.hist[G.hidx] = G.gy + 15.f;
    }

    if (G.inv > 0.f) G.inv -= dt;
    if (G.shake > 0.f) G.shake -= dt;
    if (G.flash > 0.f) G.flash -= dt;
    if (G.lvl_banner > 0.f) G.lvl_banner -= dt;
    if (G.boom > 0.f) G.boom -= dt;
    if (G.item_cd > 0.f) G.item_cd -= dt;
    if (G.sh_t > 0.f) G.sh_t -= dt;
    if (G.mg_t > 0.f) G.mg_t -= dt;
    if (G.x2_t > 0.f) G.x2_t -= dt;
    if (G.sl_t > 0.f) G.sl_t -= dt;
    for (int i = 0; i < NPOP; i++)
        if (G.pop[i].t > 0.f) G.pop[i].t -= dt;

    if (G.gs != GS_PLAY) return;

    G.gt += dt;
    G.sc_f += dt * 4.f * f * (G.x2_t > 0.f ? 2.f : 1.f);
    int lvl = 1 + game_score() / 150;
    if (lvl > G.level) { G.level = lvl; G.lvl_banner = 1.6f; sfx(5); }

    const float wdt = dt * G.wmul;      /* o mundo anda mais devagar na câmera lenta */
    G.spawn_t -= wdt;
    if (G.spawn_t <= 0.f) {
        spawn();
        float base = 1.05f / powf(f, 0.75f);
        base = clampf(base, 0.38f, 1.1f);
        G.spawn_t = base * DF.spawn * (0.7f + 0.6f * rndf());
    }

    /* "caixa" de colisão menor que o sprite, para ser justo com quem joga */
    const float rx0 = G.gx + 8.f, rx1 = G.gx + 32.f, ry0 = G.gy + 7.f, ry1 = G.gy + 20.f;
    const float cx0 = G.gx + 20.f, cy0 = G.gy + 13.f;
    for (int i = 0; i < NOBJ; i++) {
        Obj *o = &G.ob[i];
        if (!o->on) continue;
        o->x += o->vx * wdt;
        o->y += o->vy * wdt;
        if (o->vy != 0.f && (o->y < 14.f || o->y > KF_H - 18.f)) o->vy = -o->vy;
        if (o->x < -30.f) { o->on = 0; continue; }

        /* ímã: estrelas e corações perto da raposa vêm até ela */
        if (G.mg_t > 0.f && (o->kind == K_STAR || o->kind == K_HEART)) {
            float mx = cx0 - o->x, my = cy0 - o->y;
            if (mx * mx + my * my < 56.f * 56.f) {
                float k = fminf(1.f, 7.f * dt);
                o->x += mx * k; o->y += my * k;
            }
        }

        float cx = clampf(o->x, rx0, rx1), cy = clampf(o->y, ry0, ry1);
        float dx = o->x - cx, dy = o->y - cy;
        float rr = (o->kind == K_AST || o->kind == K_COMET) ? o->r - 1.f : o->r + 3.f;
        if (dx * dx + dy * dy > rr * rr) continue;

        if (o->kind == K_STAR) {
            G.orbs++;
            if (G.x2_t > 0.f) G.bonus += 10;
            G.happy = 0.6f;
            add_pop(o->x, o->y); add_burst(o->x, o->y, 5, RGB(255, 226, 110), 45.f);
            sfx(1); o->on = 0;
        } else if (o->kind == K_HEART) {
            if (G.lives < DF.maxlives) G.lives++;
            G.happy = 0.9f;
            add_pop(o->x, o->y); add_burst(o->x, o->y, 8, RGB(255, 96, 140), 55.f);
            sfx(4); o->on = 0;
        } else if (o->kind >= K_SHIELD) {
            pickup_item(o);
            o->on = 0;
        } else if (G.inv <= 0.f) {
            if (G.sh_t > 0.f) {           /* o escudo estoura no lugar da vida */
                G.sh_t = 0.f; G.inv = 0.9f; G.shake = 0.15f; G.happy = 0.f;
                add_burst(cx0, cy0, 16, PU_COL[0], 80.f);
                sfx(7);
                if (o->kind == K_COMET) o->on = 0;
                continue;
            }
            G.lives--; G.inv = 1.6f; G.shake = 0.3f; G.flash = 0.25f; G.hurt = 0.9f; G.happy = 0.f; sfx(2);
            add_burst(cx0, cy0, 12, RGB(255, 120, 100), 70.f);
            if (o->kind == K_COMET) o->on = 0;
            if (G.lives <= 0) {
                G.lives = 0; G.gs = GS_OVER; G.shake = 0.5f; sfx(3);
                G.sh_t = G.mg_t = G.x2_t = G.sl_t = 0.f;
                G.newbest = game_score() > G.bests[G.dif];
                if (G.newbest) G.bests[G.dif] = game_score();
                break;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Vida do cenário: vagalumes amigos, estrela cadente, planetas        */
/* ------------------------------------------------------------------ */
static void planet_new(int first)
{
    G.planet.r = 7.f + rndf() * 9.f;
    G.planet.x = KF_W + G.planet.r * 2.f + (first ? rndf() * KF_W : rndf() * 60.f);
    G.planet.y = 12.f + rndf() * 52.f;
    G.planet.pal = (int)(rnd() % 3u);
    G.planet.ring = (rnd() % 3u) == 0;
}

static void life_update(float dt)
{
    /* vagalumes (fogo-fátuo amigo): seguem a raposa com mola, sempre um pouco atrasados */
    float fx0 = (float)fox_x() + 18.f;
    float fy0 = (G.gs ? G.gy : trail_y(FOX_X + 10) - 15.f) + 11.f;
    const float damp = expf(-4.f * dt);
    for (int i = 0; i < NWISP; i++) {
        Wisp *w = &G.wi[i];
        float tx = fx0 + cosf(G.t * (1.3f + 0.25f * i) + i * 2.1f) * (20.f + 4.f * i);
        float ty = fy0 + sinf(G.t * (1.7f + 0.2f * i) + i * 2.1f) * (13.f + 3.f * i) - 6.f;
        w->vx += (tx - w->x) * 9.f * dt; w->vy += (ty - w->y) * 9.f * dt;
        w->vx *= damp; w->vy *= damp;
        w->x += w->vx * dt; w->y += w->vy * dt;
    }

    /* estrela cadente de vez em quando */
    G.shoot_t -= dt;
    if (!G.shoot.on && G.shoot_t <= 0.f) {
        G.shoot.on = 1;
        G.shoot.x = KF_W * (0.45f + 0.6f * rndf()); G.shoot.y = 4.f + rndf() * 40.f;
        G.shoot.vx = -(150.f + 80.f * rndf()); G.shoot.vy = 40.f + 30.f * rndf();
        G.shoot.life = 1.2f;
        G.shoot_t = 3.f + 6.f * rndf();
    }
    if (G.shoot.on) {
        G.shoot.x += G.shoot.vx * dt; G.shoot.y += G.shoot.vy * dt; G.shoot.life -= dt;
        if (G.shoot.life <= 0.f || G.shoot.x < -30.f) G.shoot.on = 0;
    }

    /* planeta passando devagar lá no fundo */
    G.planet.x -= (4.f + G.planet.r * 0.35f) * dt * G.vis;
    if (G.planet.x < -G.planet.r * 3.f) planet_new(0);

    /* linhas de velocidade */
    for (int i = 0; i < NSL; i++) {
        SLine *l = &G.sl[i];
        l->x -= l->spd * dt * G.vis;
        if (l->x < -l->len) {
            l->x = KF_W + rndf() * 80.f; l->y = 14.f + rndf() * (KF_H - 28.f);
            l->len = 8.f + rndf() * 22.f; l->spd = 220.f + 160.f * rndf();
        }
    }

    /* faíscas */
    for (int i = 0; i < NFX; i++) {
        Fx *p = &G.fx[i];
        if (p->life <= 0.f) continue;
        p->life -= dt;
        p->x += p->vx * dt; p->y += p->vy * dt;
        p->vy += 40.f * dt; p->vx -= 40.f * dt;
    }
}

void kf_init(void)
{
    memset(&G, 0, sizeof G);
    memset(&A, 0, sizeof A);
    A.noise = 0x1234567u;
    G.rng = 0x9E3779B9u;
    G.pending = -1;
    G.dif = 1;

    for (int i = 0; i < NSTARS; i++) {
        Star *s = &G.stars[i];
        s->layer = i % 3;
        s->x = rndf() * KF_W;
        s->y = rndf() * KF_H;
        s->speed = (s->layer == 0) ? 12.f : (s->layer == 1) ? 35.f : 95.f;
        s->phase = rndf() * 6.28f;
    }
    G.vis = 1.f; G.wmul = 1.f; G.shoot_t = 2.f;
    planet_new(1);
    for (int i = 0; i < NSL; i++) {
        G.sl[i].x = rndf() * KF_W; G.sl[i].y = 14.f + rndf() * (KF_H - 28.f);
        G.sl[i].len = 8.f + rndf() * 22.f; G.sl[i].spd = 220.f + 160.f * rndf();
    }
    for (int i = 0; i < NWISP; i++) { G.wi[i].x = FOX_X + 10.f * i; G.wi[i].y = 60.f; }
    apply_style(0);
}

int kf_style_count(void) { return NSTYLES; }
void kf_set_style(int i) { G.pending = ((i % NSTYLES) + NSTYLES) % NSTYLES; }
void kf_next_style(void) { kf_set_style((G.pending >= 0 ? G.pending : G.style) + 1); }
void kf_prev_style(void) { kf_set_style((G.pending >= 0 ? G.pending : G.style) - 1); }
void kf_toggle_pause(void) { G.paused = !G.paused; }
void kf_toggle_credits(void) { G.credits = !G.credits; }
int kf_is_paused(void) { return G.paused; }

/* minigame: os pedidos só viram ação dentro de kf_update (que roda com o áudio travado) */
void kf_toggle_game(void) { G.p_game = 1; }
int kf_in_game(void) { return G.gs != GS_OFF; }
void kf_set_input(float dx, float dy) { G.ix = dx; G.iy = dy; }
void kf_game_action(void) { G.p_act = 1; }
int kf_difficulty_step(int dir)     /* só vale na tela de título e no fim de jogo; devolve 1 se usou o botão */
{
    if (G.gs != GS_TITLE && G.gs != GS_OVER) return 0;
    G.dif = (G.dif + (dir > 0 ? 1 : 2)) % 3;
    sfx(5);
    return 1;
}
int kf_difficulty(void) { return G.dif; }
int kf_game_score(void) { return game_score(); }

void kf_game_info(int *score, int *lives, int *level, int *orbs)
{
    *score = game_score(); *lives = G.lives; *level = G.level; *orbs = G.orbs;
}

#ifdef KF_TEST
void kf_test_set_game(int lives, int orbs)
{
    if (lives >= 0) G.lives = lives;
    if (orbs >= 0) G.orbs = orbs;
}

void kf_test_items(void)
{
    memset(G.ob, 0, sizeof G.ob);
    for (int k = 0; k < 5; k++) {
        Obj *o = obj_new();
        if (!o) break;
        o->kind = K_SHIELD + k; o->x = 118.f + 24.f * (float)k; o->y = 44.f + 14.f * (float)(k & 1);
        o->vx = 0.f; o->r = 5.f; o->ph = 0.7f * (float)k;
    }
    G.sh_t = 15.f; G.mg_t = 5.f; G.x2_t = 6.f; G.sl_t = 3.f;
}

int kf_test_powers(void)
{
    return (G.sh_t > 0.f) + (G.mg_t > 0.f) + (G.x2_t > 0.f) + (G.sl_t > 0.f);
}
#endif

void kf_update(float dt)
{
    if (G.pending >= 0) { apply_style(G.pending); G.pending = -1; }
    if (G.p_game) { G.p_game = 0; game_toggle(); }
    if (G.p_act) {
        G.p_act = 0;
        if (!G.paused && (G.gs == GS_TITLE || G.gs == GS_OVER)) game_start();
    }
    if (G.paused) return;
    if (dt > 0.05f) dt = 0.05f;
    G.t += dt;
    if (G.banner > 0.f) G.banner -= dt;

    /* câmera lenta suaviza o ritmo do mundo; a velocidade visual acompanha o fator do jogo */
    {
        float tw = (G.gs == GS_PLAY && G.sl_t > 0.f) ? 0.55f : 1.f;
        G.wmul += (tw - G.wmul) * (1.f - expf(-6.f * dt));
    }
    if (G.gs) game_update(dt);
    {
        float tv = (G.gs == GS_PLAY) ? game_factor() * G.wmul : 1.f;
        G.vis += (tv - G.vis) * (1.f - expf(-3.f * dt));
    }
    G.tp += dt * 70.f * G.vis;
    if (G.happy > 0.f) G.happy -= dt;
    if (G.hurt > 0.f) G.hurt -= dt;

    for (int i = 0; i < NSTARS; i++) {
        Star *s = &G.stars[i];
        s->x -= s->speed * dt * G.vis;
        s->y += s->vy * dt;
        if (s->x < -4.f) { s->x += KF_W + 4; s->y = rndf() * KF_H; }
        if (s->y < -4.f) s->y += KF_H + 8;
        if (s->y > KF_H + 4.f) s->y -= KF_H + 8;
    }

    for (int i = 0; i < NSPARK; i++) {
        Spark *p = &G.sp[i];
        if (p->life > 0.f) { p->life -= dt; p->x -= 70.f * dt * G.vis; }
    }
    G.spark_acc += dt * 16.f * G.vis;
    while (G.spark_acc >= 1.f) {
        G.spark_acc -= 1.f;
        for (int i = 0; i < NSPARK; i++) {
            if (G.sp[i].life <= 0.f) {
                float x = rndf() * (fox_x() + 8);
                G.sp[i].x = x;
                G.sp[i].y = trail_y(x) + (rndf() - 0.5f) * 30.f;
                G.sp[i].maxlife = 0.5f + rndf() * 0.8f;
                G.sp[i].life = G.sp[i].maxlife;
                break;
            }
        }
    }

    life_update(dt);
}

/* ------------------------------------------------------------------ */
/* Desenho                                                            */
/* ------------------------------------------------------------------ */
static void draw_sky_body(uint32_t *fb)
{
    switch (ST->sky) {
    case SKY_CRESCENT:
        for (int y = 8; y < 40; y++)
            for (int x = 180; x < 222; x++) {
                float d1 = hypotf(x - 200.f, y - 22.f), d2 = hypotf(x - 204.f, y - 19.f);
                if (d1 <= 9.f && d2 > 8.f) put(fb, x, y, RGB(255, 244, 200));
            }
        break;
    case SKY_SUNSET: /* sol grande se pondo */
        for (int y = 76; y < KF_H; y++)
            for (int x = 160; x < 215; x++) {
                float d = hypotf(x - 188.f, y - 100.f);
                if (d <= 20.f) put(fb, x, y, lerp_c(RGB(255, 236, 120), RGB(255, 96, 56), (y - 80) / 40.f));
                else if (d <= 28.f) blend(fb, x, y, RGB(255, 140, 60), 0.18f * (28.f - d) / 8.f);
            }
        break;
    case SKY_MOON_PINK:
        for (int y = 10; y < 44; y++)
            for (int x = 178; x < 220; x++) {
                float d = hypotf(x - 198.f, y - 27.f);
                if (d <= 11.f) put(fb, x, y, RGB(255, 228, 238));
                else if (d <= 18.f) blend(fb, x, y, RGB(255, 200, 225), 0.2f * (18.f - d) / 7.f);
            }
        put(fb, 195, 24, RGB(238, 196, 214)); put(fb, 196, 24, RGB(238, 196, 214));
        put(fb, 201, 29, RGB(238, 196, 214)); put(fb, 200, 31, RGB(238, 196, 214));
        put(fb, 194, 30, RGB(238, 196, 214));
        break;
    case SKY_SYNTH_SUN: {
        const int cx = 120, cy = 80;
        for (int y = cy - 24; y < HORIZON; y++)
            for (int x = cx - 26; x < cx + 26; x++) {
                if (hypotf(x - (float)cx, y - (float)cy) > 23.f) continue;
                int below = y - (cy - 4);
                if (below > 0 && (below % 7) < below / 4) continue; /* listras */
                put(fb, x, y, lerp_c(RGB(255, 240, 110), RGB(255, 50, 170), (y - (cy - 23)) / 46.f));
            }
        break;
    }
    case SKY_MOON_BLUE:
        for (int y = 4; y < 60; y++)
            for (int x = 164; x < 228; x++) {
                float d = hypotf(x - 196.f, y - 30.f);
                if (d <= 13.f) put(fb, x, y, RGB(224, 240, 255));
                else if (d <= 26.f) { float k = (26.f - d) / 13.f; blend(fb, x, y, RGB(120, 170, 255), 0.22f * k * k); }
            }
        put(fb, 192, 27, RGB(196, 216, 240)); put(fb, 193, 27, RGB(196, 216, 240));
        put(fb, 199, 33, RGB(196, 216, 240)); put(fb, 198, 35, RGB(196, 216, 240));
        break;
    case SKY_MOON_GOLD:
        for (int y = 6; y < 50; y++)
            for (int x = 172; x < 220; x++) {
                float d = hypotf(x - 196.f, y - 28.f);
                if (d <= 12.f) put(fb, x, y, RGB(255, 224, 142));
                else if (d <= 20.f) blend(fb, x, y, RGB(255, 200, 100), 0.2f * (20.f - d) / 8.f);
            }
        break;
    }
}

static void draw_background(uint32_t *fb)
{
    for (int y = 0; y < KF_H; y++) {
        float k = (float)y / KF_H;
        uint32_t c = lerp_c(ST->sky_top, ST->sky_bot, k * sqrtf(k));
        for (int x = 0; x < KF_W; x++) fb[y * KF_W + x] = c;
    }
    draw_sky_body(fb);
}

static void draw_particles(uint32_t *fb)
{
    for (int i = 0; i < NSTARS; i++) {
        Star *s = &G.stars[i];
        int x = (int)s->x, y = (int)s->y;

        if (ST->bg == BG_GRID && y >= HORIZON - 2) continue;
        if (ST->bg == BG_EMBERS && s->layer == 0 && y > 70) continue;

        int is_star = (ST->bg == BG_STARS || ST->bg == BG_GRID || s->layer == 0);
        if (is_star) {
            if (s->layer == 0) {
                int b = 70 + (int)(50 * sinf(G.t * 2.5f + s->phase));
                put(fb, x, y, RGB(b, b, b + 30));
            } else if (s->layer == 1) {
                put(fb, x, y, RGB(190, 200, 235));
            } else {
                for (int k = 0; k < 4; k++) blend(fb, x + k, y, RGB(255, 255, 255), 1.f - k * 0.27f);
            }
            continue;
        }

        switch (ST->bg) {
        case BG_PETALS: { /* pétalas girando devagar */
            int sx = x + (int)(sinf(G.t * 2.f + s->phase) * 2.f);
            uint32_t c = s->layer == 1 ? RGB(255, 170, 200) : RGB(255, 206, 224);
            put(fb, sx, y, c);
            put(fb, sx + 1, y, c);
            if (s->layer == 2) put(fb, sx, y + 1, RGB(255, 140, 180));
            break;
        }
        case BG_EMBERS: { /* brasas subindo */
            float a = 0.55f + 0.45f * sinf(G.t * 12.f + s->phase);
            uint32_t c = s->layer == 1 ? RGB(255, 150, 50) : RGB(255, 220, 110);
            blend(fb, x, y, c, a);
            if (s->layer == 2) blend(fb, x, y + 1, RGB(255, 100, 40), a * 0.6f);
            break;
        }
        case BG_SPIRITS: { /* chamas-fantasma azuis (kitsunebi) */
            float a = 0.35f + 0.4f * sinf(G.t * 2.f + s->phase);
            uint32_t c = RGB(150, 210, 255);
            blend(fb, x, y, c, a);
            blend(fb, x + 1, y, c, a * 0.6f);
            blend(fb, x, y + 1, c, a * 0.6f);
            blend(fb, x + 1, y + 1, c, a * 0.3f);
            break;
        }
        default: break;
        }
    }
}

static void draw_grid(uint32_t *fb)
{
    const uint32_t line = RGB(255, 70, 200);
    for (int y = HORIZON; y < KF_H; y++)
        for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(20, 4, 48), 0.78f);

    float ph = fmodf(G.t * 0.9f, 1.f);
    for (int k = 0; k < 10; k++) {
        float z = (k + ph) / 10.f;
        int y = HORIZON + (int)(z * z * (KF_H - HORIZON));
        for (int x = 0; x < KF_W; x++) blend(fb, x, y, line, 0.35f + 0.5f * z);
    }
    for (int i = -14; i <= 14; i++)
        for (int y = HORIZON + 1; y < KF_H; y++) {
            int x = KF_W / 2 + (int)(i * (y - HORIZON) * 0.62f);
            blend(fb, x, y, line, 0.28f + 0.3f * (y - HORIZON) / (float)(KF_H - HORIZON));
        }
    for (int x = 0; x < KF_W; x++) blend(fb, x, HORIZON, RGB(255, 140, 230), 0.9f);
}

static void draw_trail(uint32_t *fb)
{
    const uint32_t *pal = ST->trail;
    const int xend = fox_x() + 12;

    switch (ST->trail_kind) {
    case TR_RIBBON: {
        const int BH = 2, NB = 6;
        for (int x = 0; x < xend; x++) {
            float top = trail_y((float)x) - (NB * BH) / 2.f;
            float fade = x / 50.f;
            if (fade > 1.f) fade = 1.f;
            float shimmer = 0.9f + 0.1f * sinf(x * 0.3f - G.t * 10.f);
            for (int b = 0; b < NB; b++)
                for (int d = 0; d < BH; d++)
                    blend(fb, x, (int)(top + b * BH + d), pal[b], fade * shimmer);
        }
        break;
    }
    case TR_FLAME: { /* chama que cintila e vai engrossando perto da raposa */
        static const int8_t idx[8] = { 4, 2, 1, 0, 0, 1, 2, 4 };
        for (int x = 0; x < xend; x++) {
            float taper = 0.35f + 0.65f * x / (float)xend;
            float fade = x / 40.f;
            if (fade > 1.f) fade = 1.f;
            float ty = trail_y((float)x);
            for (int b = 0; b < 8; b++) {
                int j = (int)(hash2(x / 2, (int)(G.t * 24) + b) & 1);
                float a = fade * ((b == 3 || b == 4) ? 1.f : taper);
                for (int d = 0; d < 2; d++)
                    blend(fb, x, (int)(ty - 8 + b * 2 + d) + j, pal[idx[b]], a);
            }
        }
        break;
    }
    case TR_TWIN: { /* duas fitas que se enroscam */
        for (int x = 0; x < xend; x++) {
            float amp = 5.f * fminf(1.f, (xend - x) / 30.f);
            float s = sinf((x + G.tp) * 0.14f) * amp;
            float fade = fminf(1.f, x / 50.f);
            float ty = trail_y((float)x);
            for (int r = 0; r < 2; r++) {
                float cy = ty + (r ? -s : s);
                for (int b = 0; b < 3; b++)
                    for (int d = 0; d < 2; d++)
                        blend(fb, x, (int)(cy - 3 + b * 2 + d), pal[r * 3 + b], fade * 0.95f);
            }
        }
        break;
    }
    case TR_BEADS: { /* orbes de fogo-fantasma */
        for (int x = 0; x < xend; x++)
            blend(fb, x, (int)trail_y((float)x), pal[2], 0.3f * fminf(1.f, x / 60.f));
        float scroll = fmodf(G.tp, 14.f);
        for (int j = 0;; j++) {
            float xs = xend - scroll - j * 14.f;
            if (xs < 0.f) break;
            float ys = trail_y(xs);
            float fade = fminf(1.f, xs / 60.f);
            uint32_t c = pal[j % 6];
            for (int dy = -2; dy <= 2; dy++)
                for (int dx = -2; dx <= 2; dx++)
                    if (dx * dx + dy * dy <= 5)
                        blend(fb, (int)xs + dx, (int)ys + dy, c, fade * (dx == 0 && dy == 0 ? 1.f : 0.8f));
            blend(fb, (int)xs, (int)ys, RGB(255, 255, 255), fade);
        }
        break;
    }
    case TR_PETALS: { /* chuva de pétalas de sakura que balançam */
        for (int x = 0; x < xend; x++)
            blend(fb, x, (int)trail_y((float)x), pal[3], 0.3f * fminf(1.f, x / 40.f));
        const float sp = 2.5f;
        const int f = (int)(G.tp / sp);
        const float scroll = G.tp - f * sp;
        for (int j = 0;; j++) {
            float xs = xend - scroll - j * sp;
            if (xs < 0.f) break;
            int id = j - f;
            uint32_t h = hash2(id, 17);
            float fade = fminf(1.f, xs / 40.f);
            float spread = 4.f + 9.f * (1.f - xs / (float)xend);
            float off = ((float)(h % 2001u) / 1000.f - 1.f) * spread;
            float ys = trail_y(xs) + off + sinf(G.t * 5.f + id * 1.7f) * 2.f;
            float xx = xs + sinf(G.t * 3.f + id) * 1.5f;
            uint32_t c = pal[(h >> 8) % 6u];
            int ix = (int)xx, iy = (int)ys;
            blend(fb, ix, iy, c, fade);
            if ((h >> 16) & 1u) { blend(fb, ix + 1, iy, c, fade); blend(fb, ix, iy + 1, c, fade); blend(fb, ix + 1, iy - 1, c, fade * 0.7f); }
            else                { blend(fb, ix + 1, iy + 1, c, fade); blend(fb, ix, iy + 1, c, fade); blend(fb, ix - 1, iy, c, fade * 0.7f); }
        }
        break;
    }
    case TR_AURORA: { /* cortina de aurora com poeira de estrelas */
        for (int x = 0; x < xend; x++) {
            float fade = fminf(1.f, x / 40.f);
            float ty = trail_y((float)x) + 3.f * sinf(x * 0.05f + G.t * 1.3f);
            float hue = (0.5f + 0.5f * sinf(x * 0.035f + G.tp * 0.01f)) * 4.99f;
            for (int dy = -9; dy <= 9; dy++) {
                float k = 1.f - fabsf((float)dy) / 9.5f;
                float a = sqrtf(k) * fade * (0.6f + 0.4f * sinf(x * 0.45f + G.tp * 0.12f + dy * 0.15f));
                float hh = clampf(hue + dy * 0.05f, 0.f, 4.99f);
                int i0 = (int)hh;
                uint32_t c = lerp_c(pal[i0], pal[i0 + 1], hh - i0);
                blend(fb, x, (int)(ty + dy), c, a);
            }
            uint32_t u = hash2(x + (int)G.tp, 91);
            if (u % 47u == 0) {
                int dy = (int)((u >> 8) % 27u) - 13;
                float tw = 0.5f + 0.5f * sinf(G.t * 8.f + (float)(u & 255u));
                int sx = x, sy = (int)ty + dy;
                blend(fb, sx, sy, RGB(255, 255, 255), fade * tw);
                blend(fb, sx - 1, sy, RGB(255, 255, 255), fade * tw * 0.4f);
                blend(fb, sx + 1, sy, RGB(255, 255, 255), fade * tw * 0.4f);
                blend(fb, sx, sy - 1, RGB(255, 255, 255), fade * tw * 0.4f);
                blend(fb, sx, sy + 1, RGB(255, 255, 255), fade * tw * 0.4f);
            }
        }
        break;
    }
    case TR_STRIPES: { /* listras synthwave tracejadas, com linhas de varredura */
        const int NB = 6;
        for (int x = 0; x < xend; x++) {
            float fade = fminf(1.f, x / 50.f);
            float ty = trail_y((float)x);
            for (int b = 0; b < NB; b++) {
                if (((x + (int)G.tp + b * 7) % 30) >= 22) continue;
                for (int d = 0; d < 2; d++)
                    blend(fb, x, (int)(ty - 9.f + b * 3 + d), pal[b], fade * 0.95f);
            }
        }
        break;
    }
    case TR_SHIDE: { /* fita de papel shide em ziguezague, vermelha e branca */
        const float amp = 5.5f;
        for (int x = 0; x < xend; x++) {
            float fade = fminf(1.f, x / 50.f);
            float ty = trail_y((float)x);
            int ya = 0, yb = 0;
            for (int q = 0; q < 2; q++) {
                int xi = x + q + (int)G.tp;
                int seg = xi / 6;
                float ph = (xi % 6) / 5.f;
                float y = ty + (((seg & 1) ? ph : 1.f - ph) * 2.f - 1.f) * amp;
                if (q == 0) ya = (int)y; else yb = (int)y;
            }
            int lo = ya < yb ? ya : yb, hi = ya < yb ? yb : ya;
            int seg0 = (x + (int)G.tp) / 6;
            uint32_t c = (seg0 & 1) ? pal[1] : pal[0];
            for (int yy = lo - 1; yy <= hi + 3; yy++)
                blend(fb, x, yy, yy >= hi + 3 ? pal[2] : c, fade);
        }
        break;
    }
    }
}

static void draw_sparks(uint32_t *fb)
{
    for (int i = 0; i < NSPARK; i++) {
        Spark *p = &G.sp[i];
        if (p->life <= 0.f) continue;
        float f = p->life / p->maxlife;
        int x = (int)p->x, y = (int)p->y;
        uint32_t c = ST->trail[0];
        c = lerp_c(c, RGB(255, 255, 255), 0.6f);
        blend(fb, x, y, c, f + 0.2f);
        if (f > 0.5f) {
            blend(fb, x - 1, y, c, f);
            blend(fb, x + 1, y, c, f);
            blend(fb, x, y - 1, c, f);
            blend(fb, x, y + 1, c, f);
        }
    }
}

static void draw_ring(uint32_t *fb, float cx, float cy, float rx, float ry, uint32_t c, float al)
{
    int n = (int)(6.2832f * (rx > ry ? rx : ry) * 1.2f) + 8;
    for (int i = 0; i < n; i++) {
        float a = 6.2832f * (float)i / (float)n;
        blend(fb, (int)lroundf(cx + cosf(a) * rx), (int)lroundf(cy + sinf(a) * ry), c, al);
    }
}

/* ícones 7x7 dos itens: X cor do item, o versão clara, W branco, R vermelho, B azul */
static const char *PU_IMG[5][7] = {
    { "XXXXXXX", "XoooooX", "XoooooX", "XoooooX", ".XoooX.", "..XoX..", "...X..." },    /* escudo */
    { "WW...WW", "RR...RR", "RR...RR", "RR...RR", "RRR.RRR", ".RRRRR.", "..RRR.." },    /* ímã */
    { 0 },                                                                              /* x2 (texto) */
    { "XXXXXXX", ".XoooX.", "..XoX..", "...o...", "..XoX..", ".XoooX.", "XXXXXXX" },    /* ampulheta */
    { "...X...", "..XX...", ".XXoX..", ".XooXX.", "XXooXX.", "XoooXX.", ".XXXX.." },    /* fogo-fátuo */
};

static void draw_pu_icon(uint32_t *fb, int x, int y, int kind, float pulse)
{
    const uint32_t col = PU_COL[kind - K_SHIELD];
    const uint32_t lt = lerp_c(col, RGB(255, 255, 255), 0.55f);
    for (int j = 0; j < 9; j++)
        for (int i = 0; i < 9; i++) {
            if ((i == 0 || i == 8) && (j == 0 || j == 8)) continue;
            int edge = (i == 0 || i == 8 || j == 0 || j == 8);
            if (edge) blend(fb, x + i, y + j, col, 0.55f + 0.4f * pulse);
            else blend(fb, x + i, y + j, RGB(10, 8, 30), 0.78f);
        }
    if (kind == K_X2) { draw_text(fb, x + 1, y + 2, 1, col, "X2"); return; }
    for (int j = 0; j < 7; j++)
        for (int i = 0; i < 7; i++) {
            char ch = PU_IMG[kind - K_SHIELD][j][i];
            if (ch == 'X') put(fb, x + 1 + i, y + 1 + j, col);
            else if (ch == 'o') put(fb, x + 1 + i, y + 1 + j, lt);
            else if (ch == 'W') put(fb, x + 1 + i, y + 1 + j, RGB(255, 255, 255));
            else if (ch == 'R') put(fb, x + 1 + i, y + 1 + j, RGB(255, 90, 110));
            else if (ch == 'B') put(fb, x + 1 + i, y + 1 + j, RGB(120, 170, 255));
        }
}

static void draw_item(uint32_t *fb, const Obj *o)
{
    float pulse = 0.5f + 0.5f * sinf(G.t * 6.f + o->ph);
    float bob = sinf(G.t * 4.f + o->ph) * 1.2f;
    int x = (int)o->x, y = (int)(o->y + bob);
    draw_ring(fb, (float)x, (float)y, 7.f + pulse * 1.5f, 7.f + pulse * 1.5f, PU_COL[o->kind - K_SHIELD], 0.35f);
    draw_pu_icon(fb, x - 4, y - 4, o->kind, pulse);
}

/* auras dos itens ativos, desenhadas atrás da raposa */
static void draw_auras(uint32_t *fb, int fx, int fy)
{
    const float cx = (float)fx + 18.f, cy = (float)fy + 12.f;
    if (G.mg_t > 0.f) {
        for (int k = 0; k < 2; k++) {
            float ph = fmodf(G.t * 1.6f + k * 0.5f, 1.f);
            float r = 8.f + ph * 44.f;
            draw_ring(fb, cx, cy, r, r * 0.75f, PU_COL[1], (1.f - ph) * 0.55f);
        }
    }
    if (G.x2_t > 0.f) {
        for (int k = 0; k < 4; k++) {
            float a = G.t * 3.f + k * 1.5708f;
            int x = (int)(cx + cosf(a) * 24.f), y = (int)(cy + sinf(a) * 16.f);
            float tw = 0.5f + 0.5f * sinf(G.t * 14.f + k * 1.7f);
            put(fb, x, y, RGB(255, 236, 140));
            blend(fb, x - 1, y, PU_COL[2], tw); blend(fb, x + 1, y, PU_COL[2], tw);
            blend(fb, x, y - 1, PU_COL[2], tw); blend(fb, x, y + 1, PU_COL[2], tw);
        }
    }
}

static void draw_shield(uint32_t *fb, int fx, int fy)
{
    if (G.sh_t <= 0.f) return;
    float al = 0.5f + 0.2f * sinf(G.t * 8.f);
    if (G.sh_t < 3.f && ((int)(G.t * 10.f) & 1)) al *= 0.3f;   /* pisca antes de acabar */
    const float cx = (float)fx + 18.f, cy = (float)fy + 12.f;
    draw_ring(fb, cx, cy, 26.f, 17.f, PU_COL[0], al);
    draw_ring(fb, cx, cy, 25.f, 16.f, PU_COL[0], al * 0.4f);
    /* brilhinho que gira na bolha */
    float a = G.t * 2.f;
    blend(fb, (int)(cx + cosf(a) * 26.f), (int)(cy + sinf(a) * 17.f), RGB(255, 255, 255), 0.9f);
}

static void draw_fox(uint32_t *fb)
{
    int fx = FOX_X, fy;
    float vy = 0.f, sp = 0.25f;
    if (G.gs) {
        fx = (int)G.gx;
        fy = (int)G.gy;
        vy = G.gvy;
        sp = clampf((G.vis - 1.f) / 1.4f, 0.f, 1.f);
    } else {
        fy = (int)(trail_y(FOX_X + 10) - 15.f);
    }
    draw_auras(fb, fx, fy);

    const int blinking = (G.inv > 0.f && ((int)(G.t * 18.f) & 1));   /* pisca ao levar dano */
    if (!blinking) {
        FoxPose p;
        p.t = G.t; p.speed = sp; p.vy = vy;
        p.mood = G.hurt > 0.f ? 2 : ((G.happy > 0.f || (!G.gs && fmodf(G.t, 11.f) < 1.4f)) ? 1 : 0);
        int cyc = (int)(G.t / 3.1f);
        float bt = G.t - (float)cyc * 3.1f;
        p.blink = (bt < 0.11f && (hash2(cyc, 3) % 4u) != 0) || (bt > 0.25f && bt < 0.36f && (hash2(cyc, 5) % 3u) == 0);
        static uint8_t cv[CH][CW];
        body_anim(ST, G.t);
        compose_fox(cv, &p);
        for (int y = 0; y < CH; y++)
            for (int x = 0; x < CW; x++) {
                uint8_t c = cv[y][x];
                if (c) put(fb, fx - CX0 + x, fy - CY0 + y, foxpal[c]);
            }
    }
    draw_shield(fb, fx, fy);
}

/* vagalumes amigos (fogo-fátuo) que seguem a raposa */
static void draw_wisps(uint32_t *fb)
{
    const uint32_t c = lerp_c(ST->trail[1], RGB(255, 255, 255), 0.5f);
    for (int i = 0; i < NWISP; i++) {
        const Wisp *w = &G.wi[i];
        float a = 0.6f + 0.4f * sinf(G.t * 9.f + i * 2.f);
        int x = (int)w->x, y = (int)w->y;
        blend(fb, x - 1, y, c, 0.5f * a); blend(fb, x + 1, y, c, 0.5f * a);
        blend(fb, x, y - 1, c, 0.5f * a); blend(fb, x, y + 1, c, 0.5f * a);
        blend(fb, x - 1, y - 1, c, 0.2f * a); blend(fb, x + 1, y + 1, c, 0.2f * a);
        blend(fb, x + 1, y - 1, c, 0.2f * a); blend(fb, x - 1, y + 1, c, 0.2f * a);
        put(fb, x, y, RGB(255, 255, 255));
    }
}

static void draw_fx(uint32_t *fb)
{
    for (int i = 0; i < NFX; i++) {
        const Fx *p = &G.fx[i];
        if (p->life <= 0.f) continue;
        float f = p->life / p->maxlife;
        int x = (int)p->x, y = (int)p->y;
        put(fb, x, y, lerp_c(p->c, RGB(255, 255, 255), f * 0.5f));
        if (f > 0.55f) { blend(fb, x + 1, y, p->c, 0.6f); blend(fb, x - 1, y, p->c, 0.6f); blend(fb, x, y + 1, p->c, 0.6f); blend(fb, x, y - 1, p->c, 0.6f); }
    }
}

/* fundo com vida: planeta passando e estrela cadente */
static void draw_life_back(uint32_t *fb)
{
    static const uint32_t PL[3][2] = {
        { RGB(190, 150, 255), RGB(60, 40, 110) }, { RGB(255, 180, 140), RGB(110, 50, 60) }, { RGB(140, 230, 230), RGB(30, 80, 100) } };
    const float r = G.planet.r;
    const int cx = (int)G.planet.x, cy = (int)G.planet.y, ri = (int)r;
    for (int dy = -ri; dy <= ri; dy++)
        for (int dx = -ri; dx <= ri; dx++) {
            if ((float)(dx * dx + dy * dy) > r * r) continue;
            float lit = clampf(0.55f - ((float)dx * 0.55f + (float)dy * 0.6f) / (r * 1.7f), 0.f, 1.f);
            blend(fb, cx + dx, cy + dy, lerp_c(PL[G.planet.pal][1], PL[G.planet.pal][0], lit), 0.85f);
        }
    if (G.planet.ring) {
        for (int i = 0; i < 90; i++) {
            float a = 6.2832f * (float)i / 90.f;
            float rx = cosf(a) * r * 1.9f, ry = sinf(a) * r * 0.45f - rx * 0.15f;
            if (sinf(a) < 0.f && rx * rx + ry * ry < r * r) continue;   /* a metade de trás some atrás do planeta */
            blend(fb, cx + (int)rx, cy + (int)ry, PL[G.planet.pal][0], 0.7f);
        }
    }
    if (G.shoot.on) {
        float vl = sqrtf(G.shoot.vx * G.shoot.vx + G.shoot.vy * G.shoot.vy);
        float ux = G.shoot.vx / vl, uy = G.shoot.vy / vl;
        float al = clampf(G.shoot.life * 1.5f, 0.f, 1.f);
        for (int i = 0; i < 18; i++) {
            float k = 1.f - (float)i / 18.f;
            blend(fb, (int)(G.shoot.x - ux * i), (int)(G.shoot.y - uy * i), lerp_c(ST->trail[1], RGB(255, 255, 255), k), k * al);
        }
        put(fb, (int)G.shoot.x, (int)G.shoot.y, RGB(255, 255, 255));
    }
}

static void draw_speed_lines(uint32_t *fb)
{
    if (G.gs != GS_PLAY || G.vis <= 1.12f) return;
    float a = clampf((G.vis - 1.1f) * 0.25f, 0.f, 0.35f);
    for (int i = 0; i < NSL; i++) {
        const SLine *l = &G.sl[i];
        for (int k = 0; k < (int)l->len; k++)
            blend(fb, (int)l->x + k, (int)l->y, RGB(220, 215, 255), a * (1.f - (float)k / l->len));
    }
}

static void draw_hud(uint32_t *fb)
{
    char buf[48];
    int total = (int)G.t;
    snprintf(buf, sizeof buf, "%02d:%02d:%02d", total / 3600, (total / 60) % 60, total % 60);
    draw_text_shadow(fb, 6, 5, 1, RGB(200, 190, 255), "TEMPO DE VOO");
    draw_text_shadow(fb, 6, 12, 2, RGB(255, 255, 255), buf);

    int cl = (int)(G.t * 1.37f);
    snprintf(buf, sizeof buf, "%d.%02d ANOS-LUZ", cl / 100, cl % 100);
    draw_text_shadow(fb, KF_W - 6 - text_w(buf, 1), 5, 1, RGB(200, 190, 255), buf);
    draw_text_shadow(fb, KF_W - 6 - text_w(ST->name, 1), 12, 1, ST->trail[2], ST->name);

    const char *hint = "X ESTILO  QUADRADO PAUSA  TRIANGULO CREDITOS  O SAIR";
    draw_text_shadow(fb, (KF_W - text_w(hint, 1)) / 2, KF_H - 9, 1, RGB(160, 150, 210), hint);

    if (G.banner > 0.f) {
        snprintf(buf, sizeof buf, "ESTILO: %s", ST->name);
        draw_text_center(fb, 26, 2, ST->trail[1], buf);
        snprintf(buf, sizeof buf, "%d DE %d", G.style + 1, NSTYLES);
        draw_text_center(fb, 40, 1, RGB(220, 215, 255), buf);
    }
    if (G.paused) draw_text_center(fb, 56, 2, RGB(255, 255, 255), "PAUSA");
}

static void draw_credits(uint32_t *fb)
{
    const int x0 = 20, y0 = 20, x1 = 220, y1 = 115;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) blend(fb, x, y, RGB(10, 8, 30), 0.85f);
    for (int x = x0; x < x1; x++) { put(fb, x, y0, RGB(150, 110, 255)); put(fb, x, y1 - 1, RGB(150, 110, 255)); }
    for (int y = y0; y < y1; y++) { put(fb, x0, y, RGB(150, 110, 255)); put(fb, x1 - 1, y, RGB(150, 110, 255)); }

    draw_text_center(fb, 28, 2, RGB(255, 190, 90), "KITSUNE FLY");
    draw_text_center(fb, 46, 1, RGB(200, 190, 255), "UM APP FEITO COM CARINHO POR");
    draw_text_center(fb, 56, 2, RGB(255, 255, 255), "MR.KITSUNE9");
    draw_text_center(fb, 76, 1, RGB(200, 190, 255), "RAPOSAS, MUSICAS E CODIGO ORIGINAIS");
    draw_text_center(fb, 86, 1, RGB(200, 190, 255), "INSPIRADO NO CLIMA DOS MEMES VOADORES");
    draw_text_center(fb, 100, 1, RGB(140, 130, 190), "TRIANGULO FECHA");
}

/* ------------------------------------------------------------------ */
/* Minigame: desenho                                                  */
/* ------------------------------------------------------------------ */
static void draw_heart(uint32_t *fb, int x, int y, uint32_t c)
{
    static const char *H[5] = { ".XX.XX.", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..." };
    for (int r = 0; r < 5; r++)
        for (int k = 0; k < 7; k++)
            if (H[r][k] == 'X') put(fb, x + k, y + r, c);
}

static void draw_asteroid(uint32_t *fb, int cx, int cy, int r, float ph)
{
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > r * r + 1) continue;
            if (d2 > (r - 1) * (r - 1) + 1) { put(fb, cx + dx, cy + dy, RGB(44, 36, 54)); continue; }
            float lit = clampf(0.5f - (float)(dx + dy) / (float)(2 * r + 1), 0.f, 1.f);
            put(fb, cx + dx, cy + dy, lerp_c(RGB(78, 66, 86), RGB(184, 166, 176), lit));
        }
    if (r >= 5) {   /* crateras */
        int ax = cx + (int)(cosf(ph) * (float)r * 0.4f), ay = cy + (int)(sinf(ph) * (float)r * 0.4f);
        put(fb, ax, ay, RGB(52, 44, 62)); put(fb, ax + 1, ay, RGB(52, 44, 62));
        put(fb, cx - (ax - cx), cy - (ay - cy) + 1, RGB(60, 50, 70));
    }
}

static void draw_star_orb(uint32_t *fb, int x, int y, float ph)
{
    float p = 0.5f + 0.5f * sinf(G.t * 8.f + ph);
    const uint32_t c = RGB(255, 226, 110);
    put(fb, x, y, RGB(255, 255, 240));
    put(fb, x - 1, y, c); put(fb, x + 1, y, c); put(fb, x, y - 1, c); put(fb, x, y + 1, c);
    blend(fb, x - 2, y, c, 0.4f + 0.6f * p); blend(fb, x + 2, y, c, 0.4f + 0.6f * p);
    blend(fb, x, y - 2, c, 0.4f + 0.6f * p); blend(fb, x, y + 2, c, 0.4f + 0.6f * p);
    blend(fb, x - 1, y - 1, c, 0.3f * p); blend(fb, x + 1, y - 1, c, 0.3f * p);
    blend(fb, x - 1, y + 1, c, 0.3f * p); blend(fb, x + 1, y + 1, c, 0.3f * p);
}

static void draw_comet(uint32_t *fb, int x, int y)
{
    const uint32_t c = lerp_c(ST->trail[1], RGB(255, 255, 255), 0.4f);
    for (int i = 1; i < 26; i++) {
        float a = 0.9f * (1.f - i / 26.f);
        blend(fb, x + i, y, c, a);
        if (i < 16) { blend(fb, x + i, y - 1, c, a * 0.45f); blend(fb, x + i, y + 1, c, a * 0.45f); }
    }
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            put(fb, x + dx, y + dy, (dx != 0 && dy != 0) ? c : RGB(255, 255, 255));
}

static void draw_objects(uint32_t *fb)
{
    for (int i = 0; i < NOBJ; i++) {
        const Obj *o = &G.ob[i];
        if (!o->on) continue;
        int x = (int)o->x, y = (int)o->y;
        switch (o->kind) {
        case 0: draw_asteroid(fb, x, y, (int)(o->r + 0.5f), o->ph); break;
        case 1: draw_star_orb(fb, x, y, o->ph); break;
        case 2: draw_heart(fb, x - 3, y - 2, RGB(255, 96, 140)); break;
        case 3: draw_comet(fb, x, y); break;
        default: draw_item(fb, o); break;
        }
    }
}

static void draw_pops(uint32_t *fb)
{
    for (int i = 0; i < NPOP; i++) {
        const Pop *p = &G.pop[i];
        if (p->t <= 0.f) continue;
        float rad = (0.35f - p->t) * 60.f + 2.f;
        for (int k = 0; k < 8; k++) {
            float a = (float)k * 0.7854f;
            blend(fb, (int)(p->x + cosf(a) * rad), (int)(p->y + sinf(a) * rad), RGB(255, 236, 140), p->t / 0.35f + 0.2f);
        }
    }
}

static void apply_shake(uint32_t *fb)
{
    if (G.shake <= 0.f) return;
    static uint32_t tmp[KF_W * KF_H];
    memcpy(tmp, fb, sizeof tmp);
    int amp = 1 + (int)(G.shake * 6.f);
    int ox = (int)(hash2((int)(G.t * 60.f), 7) % (uint32_t)(2 * amp + 1)) - amp;
    int oy = (int)(hash2((int)(G.t * 60.f), 9) % (uint32_t)(2 * amp + 1)) - amp;
    for (int y = 0; y < KF_H; y++)
        for (int x = 0; x < KF_W; x++) {
            int sx = x - ox, sy = y - oy;
            fb[y * KF_W + x] = (sx >= 0 && sy >= 0 && sx < KF_W && sy < KF_H) ? tmp[sy * KF_W + sx] : RGB(0, 0, 0);
        }
}

static void panel(uint32_t *fb, int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) blend(fb, x, y, RGB(10, 8, 30), 0.85f);
    for (int x = x0; x < x1; x++) { put(fb, x, y0, RGB(150, 110, 255)); put(fb, x, y1 - 1, RGB(150, 110, 255)); }
    for (int y = y0; y < y1; y++) { put(fb, x0, y, RGB(150, 110, 255)); put(fb, x1 - 1, y, RGB(150, 110, 255)); }
}

static void draw_game_hud(uint32_t *fb)
{
    char buf[64];
    const uint32_t dim = RGB(200, 190, 255), faint = RGB(140, 130, 190);

    if (G.gs == GS_PLAY || G.gs == GS_OVER) {
        snprintf(buf, sizeof buf, "%05d", game_score());
        draw_text_shadow(fb, 6, 5, 1, dim, "PONTOS");
        draw_text_shadow(fb, 6, 12, 2, RGB(255, 255, 255), buf);
        snprintf(buf, sizeof buf, "FASE %d", G.level);
        draw_text_shadow(fb, (KF_W - text_w(buf, 1)) / 2, 5, 1, dim, buf);
        for (int i = 0; i < G.lives && i < 5; i++) draw_heart(fb, KF_W - 13 - i * 9, 5, RGB(255, 96, 140));
        snprintf(buf, sizeof buf, "ESTRELAS %d", G.orbs);
        draw_text_shadow(fb, KF_W - 6 - text_w(buf, 1), 14, 1, RGB(255, 226, 110), buf);
        if (G.gs == GS_PLAY) {
            /* medidor de velocidade */
            float f = game_factor();
            snprintf(buf, sizeof buf, "VELOCIDADE %d.%dX", (int)f, ((int)(f * 10.f)) % 10);
            draw_text_shadow(fb, 6, 23, 1, dim, buf);
            float fill = clampf((f - 1.f) / (DF.cap - 1.f), 0.f, 1.f);
            const uint32_t bc = lerp_c(RGB(110, 255, 170), RGB(255, 90, 90), fill);
            for (int x = 0; x < 60; x++) {
                put(fb, 6 + x, 30, RGB(40, 34, 80)); put(fb, 6 + x, 31, RGB(40, 34, 80));
                if ((float)x < 60.f * fill + 1.f) { put(fb, 6 + x, 30, bc); put(fb, 6 + x, 31, bc); }
            }
            /* itens ativos, com a barrinha do tempo que falta */
            const float tl[4] = { G.sh_t, G.mg_t, G.x2_t, G.sl_t };
            const float mx[4] = { 20.f, 9.f, 10.f, 5.f };
            const int kd[4] = { K_SHIELD, K_MAGNET, K_X2, K_SLOW };
            int slot = 0;
            for (int i = 0; i < 4; i++) {
                if (tl[i] <= 0.f) continue;
                int x = 6 + slot * 12, y = KF_H - 24;
                draw_pu_icon(fb, x, y, kd[i], 0.5f + 0.5f * sinf(G.t * 6.f));
                int w = (int)(9.f * clampf(tl[i] / mx[i], 0.f, 1.f));
                for (int k = 0; k < 9; k++) { put(fb, x + k, y + 10, RGB(40, 34, 80)); if (k < w) put(fb, x + k, y + 10, PU_COL[kd[i] - K_SHIELD]); }
                slot++;
            }
        }
    }
    if (G.gs == GS_PLAY) {
        const char *hint = "DIRECIONAL MOVE   QUADRADO PAUSA   O SAIR";
        draw_text_shadow(fb, (KF_W - text_w(hint, 1)) / 2, KF_H - 9, 1, faint, hint);
        if (G.lvl_banner > 0.f) {
            snprintf(buf, sizeof buf, "FASE %d", G.level);
            draw_text_center(fb, 44, 2, ST->trail[1], buf);
        }
    }
    if (G.banner > 0.f) {
        snprintf(buf, sizeof buf, "ESTILO: %s", ST->name);
        draw_text_center(fb, 26, 1, ST->trail[1], buf);
    }

    if (G.gs == GS_TITLE) {
        panel(fb, 28, 16, 212, 124);
        draw_text_center(fb, 22, 2, RGB(255, 190, 90), "KITSUNE A DERIVA");
        draw_text_center(fb, 41, 1, dim, "VOCE SE PERDEU NO ESPACO!");
        draw_text_center(fb, 51, 1, RGB(255, 255, 255), "COLETE AS ESTRELAS E DESVIE");
        snprintf(buf, sizeof buf, "DOS ASTEROIDES. VOCE TEM %d VIDAS.", DF.lives);
        draw_text_center(fb, 59, 1, RGB(255, 255, 255), buf);
        draw_text_center(fb, 69, 1, dim, "ANALOGICO OU DIRECIONAL MOVE");
        draw_text_center(fb, 77, 1, dim, "CORACAO: VIDA EXTRA");
        draw_text_center(fb, 85, 1, dim, "ITENS: ESCUDO IMA X2 TEMPO FOGO");
        snprintf(buf, sizeof buf, "< %s >", DF.name);
        draw_text_center(fb, 94, 1, DF.col, buf);
        draw_text_center(fb, 101, 1, faint, "L1 R1 DIFICULDADE");
        if (G.bests[G.dif] > 0) {
            snprintf(buf, sizeof buf, "RECORDE: %d", G.bests[G.dif]);
            draw_text_center(fb, 108, 1, RGB(255, 226, 110), buf);
        }
        draw_text_center(fb, 115, 1, (((int)(G.t * 2.f)) & 1) ? RGB(255, 255, 255) : RGB(255, 190, 90), "X COMECAR  CIRCULO VOLTAR");
    }
    if (G.gs == GS_OVER) {
        panel(fb, 40, 24, 200, 114);
        draw_text_center(fb, 31, 3, RGB(255, 110, 120), "FIM DE JOGO");
        snprintf(buf, sizeof buf, "PONTOS: %d", game_score());
        draw_text_center(fb, 54, 2, RGB(255, 255, 255), buf);
        if (G.newbest) {
            draw_text_center(fb, 72, 1, RGB(255, 226, 110), "NOVO RECORDE!");
        } else {
            snprintf(buf, sizeof buf, "RECORDE: %d", G.bests[G.dif]);
            draw_text_center(fb, 72, 1, dim, buf);
        }
        snprintf(buf, sizeof buf, "< %s >  L1 R1", DF.name);
        draw_text_center(fb, 82, 1, DF.col, buf);
        draw_text_center(fb, 94, 1, RGB(255, 255, 255), "X JOGAR DE NOVO");
        draw_text_center(fb, 104, 1, faint, "CIRCULO VOLTAR");
    }
    if (G.paused) draw_text_center(fb, 56, 2, RGB(255, 255, 255), "PAUSA");
}

void kf_render(uint32_t *fb)
{
    draw_background(fb);
    draw_life_back(fb);
    draw_particles(fb);
    if (ST->bg == BG_GRID) draw_grid(fb);
    if (G.gs) draw_speed_lines(fb);
    if (G.gs) draw_objects(fb);
    draw_trail(fb);
    draw_sparks(fb);
    draw_wisps(fb);
    draw_fox(fb);
    if (G.gs) {
        draw_fx(fb);
        draw_pops(fb);
        if (G.boom > 0.f) {      /* onda do fogo-fátuo */
            float r = (0.6f - G.boom) * 420.f, al = G.boom / 0.6f;
            float cx = G.gx + 18.f, cy = G.gy + 12.f;
            draw_ring(fb, cx, cy, r, r * 0.75f, PU_COL[4], al);
            draw_ring(fb, cx, cy, r * 0.93f, r * 0.7f, RGB(255, 255, 255), al * 0.6f);
        }
        if (G.gs == GS_PLAY && G.sl_t > 0.f) {      /* câmera lenta: tom azulado */
            float a = 0.10f * clampf(G.sl_t, 0.f, 1.f);
            for (int y = 0; y < KF_H; y++)
                for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(70, 90, 220), a);
        }
        apply_shake(fb);
        if (G.flash > 0.f) {
            float a = G.flash * 1.6f;
            for (int y = 0; y < KF_H; y++)
                for (int x = 0; x < KF_W; x++) blend(fb, x, y, RGB(255, 40, 60), a);
        }
        draw_game_hud(fb);
    } else {
        draw_hud(fb);
        if (G.credits) draw_credits(fb);
    }
}
